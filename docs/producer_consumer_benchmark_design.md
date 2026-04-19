# 生产者-消费者并发实验框架设计

## Context

操作系统课程实验：以单生产者单消费者多缓冲为对照，研究 x 个生产者 × y 个消费者 × z 个缓冲区在不同同步策略下的性能关系。聚焦消息队列业务场景，产出可复用的实验框架。

## 技术栈

- **核心实验**：C + pthreads（贴近 OS 原语）
- **分析可视化**：Python（matplotlib/pandas）
- **构建系统**：Makefile

---

## 架构：分层实验框架

```
produce_consume/
├── src/
│   ├── core/                        # 同步核心层
│   │   ├── buffer.h / buffer.c      # 环形缓冲区
│   │   ├── sync.h                   # 统一同步策略接口
│   │   ├── sync_semaphore.c         # 信号量实现
│   │   ├── sync_condvar.c           # 条件变量实现
│   │   └── sync_lockfree.c          # 无锁队列（CAS）实现
│   ├── workload/                    # 业务场景层
│   │   ├── workload.h               # 统一负载接口
│   │   └── wl_msg_queue.c           # 消息队列场景
│   ├── metrics/                     # 测量层
│   │   ├── metrics.h / metrics.c    # 指标收集
│   │   └── reporter.c              # CSV/JSON 导出
│   ├── deadlock/
│   │   └── deadlock_demo.c          # 死锁演示
│   └── main.c                       # 入口：参数解析 + 组件组装
├── scripts/
│   ├── runner.py                    # 批量实验运行器
│   ├── analyze.py                   # 数据分析
│   ├── visualize.py                 # 可视化图表
│   └── config/
│       └── experiments.yaml         # 实验参数配置
├── results/
│   ├── raw/                         # 原始 CSV 数据
│   └── figures/                     # 图表输出
├── Makefile
└── docs/
```

设计原则：同步策略、业务场景、性能测量三个维度正交，通过统一接口解耦。改一个维度不影响其他维度。

---

## C 核心设计

### 统一同步接口（策略模式）

```c
typedef struct {
    void* ctx;
    int  (*init)(void* ctx, int buf_size);
    void (*producer_enter)(void* ctx);
    void (*producer_exit)(void* ctx);
    void (*consumer_enter)(void* ctx);
    void (*consumer_exit)(void* ctx);
    void (*destroy)(void* ctx);
} sync_ops_t;
```

三种实现：
- **sync_semaphore**：POSIX 信号量 sem_t（empty/full/mutex）
- **sync_condvar**：pthread_mutex_t + pthread_cond_t（not_full/not_empty）
- **sync_lockfree**：原子操作 + CAS（__atomic 内建函数）

### 环形缓冲区

```c
typedef struct {
    void**   items;
    int      capacity;
    int      head;      // 写位置
    int      tail;      // 读位置
    _Atomic int count;  // 当前元素数（用于监控）
} ring_buffer_t;
```

缓冲区本身不做同步，同步完全由 sync_ops_t 负责。

### 消息模型

```c
typedef struct {
    uint64_t id;
    uint64_t timestamp_ns;
    int      producer_id;
    int      priority;       // 0-3
    int      payload_size;
    char     payload[];
} message_t;
```

### 线程模型

- 每个生产者/消费者 = 1 个 pthread
- `thread_ctx_t` 包含：线程 ID、角色、指标收集器引用
- 主线程：创建线程 → 等待结束 → 汇总指标

### 命令行接口

```
./producer_consumer \
    --producers=4 --consumers=2 --bufsize=16 \
    --sync=semaphore --workload=msg_queue \
    --duration=10 --output=results/raw/run001.csv
```

---

## 消息队列场景深度设计

### 消费者处理模拟

非简单丢弃，模拟真实业务：
1. **解析**：读取消息头，校验序号连续性（检测消息丢失）
2. **路由**：根据 priority 分发到不同处理路径（不同耗时）
3. **确认**：记录处理完成时间，计算端到端延迟

### 五个深挖实验维度

#### 1. 消息积压与背压 (Backpressure)
- 固定 z=64，快生产(0.1ms) + 慢消费(5ms)
- 测量吞吐量退化曲线
- 对应：Kafka 消费者 lag、RabbitMQ QoS prefetch

#### 2. 消费者组扩缩容
- 运行时从 y=1 逐步增到 y=16
- 记录每阶段吞吐和延迟
- 对应：K8s HPA 根据队列深度扩缩 pod

#### 3. 消息公平性
- x=8 不同速率生产者
- 测量每个来源的平均延迟
- 对应：多租户消息系统的公平调度

#### 4. 削峰填谷
- burst(100msg/s, 1s) + idle(0, 2s) 交替
- 不同 z 下消费者延迟稳定性
- 对应：秒杀/热点事件时的队列缓冲

#### 5. 有序性保证
- 单生产者严格递增序号 → 多消费者
- 检查不同同步策略下的顺序性
- 对应：Kafka partition 内有序保证

---

## 实验参数空间

### 独立变量

| 维度 | 参数 | 取值范围 |
|------|------|---------|
| 并发度 | 生产者数 x | 1, 2, 4, 8, 16, 32 |
| 并发度 | 消费者数 y | 1, 2, 4, 8, 16, 32 |
| 缓冲区 | 槽位数 z | 1, 4, 16, 64, 256, 1024 |
| 同步策略 | 机制类型 | semaphore, condvar, lock-free |
| 负载强度 | 生产/消费耗时 | fast(0ms), medium(1ms), slow(10ms), mixed |

### 因变量（测量指标）

| 指标 | 测量方法 |
|------|---------|
| 吞吐量 (items/sec) | 完成总数 / 运行时间 |
| 平均延迟 | 每个 item 的生产→消费时间戳差 |
| P99 延迟 | 延迟分布第 99 百分位 |
| CPU 利用率 | clock_gettime(CLOCK_THREAD_CPUTIMEOFDAY) |
| 锁竞争率 | lock wait 时间占比 |
| 缓冲区利用率 | 周期性采样 count/capacity |

### 核心实验组

1. **缓冲区大小扫描**：x=4, y=4, 扫描 z=1~1024
2. **生产者/消费者比例**：z=64, 扫描 x:y 从 1:8 到 8:1
3. **并发度扩展**：x=y, 从 1 到 32
4. **同步策略对比**：x=8, y=8, z=64, 切换策略
5. **死锁演示**：交换 lock(mutex) 和 P(empty) 顺序
6. **负载不对称**：快生产+慢消费 / 慢生产+快消费

---

## Python 分析与可视化

### 工具链
- `runner.py`：读取 experiments.yaml → 批量执行 C 程序 → 收集 CSV
- `analyze.py`：统计分析（均值、方差、百分位）
- `visualize.py`：图表生成

### 实验配置 (experiments.yaml)

```yaml
experiments:
  buffer_sweep:
    description: "缓冲区大小对吞吐量的影响"
    fixed: { producers: 4, consumers: 4, sync: semaphore }
    sweep: { bufsize: [1, 4, 16, 64, 256, 1024] }
    repeat: 5
    duration: 10s

  ratio_sweep:
    description: "生产者/消费者比例的影响"
    fixed: { bufsize: 64, sync: semaphore }
    sweep:
      - { producers: 1, consumers: 8 }
      - { producers: 2, consumers: 4 }
      - { producers: 4, consumers: 4 }
      - { producers: 4, consumers: 2 }
      - { producers: 8, consumers: 1 }
    repeat: 5
    duration: 10s

  sync_compare:
    description: "同步策略对比"
    fixed: { producers: 8, consumers: 8, bufsize: 64 }
    sweep: { sync: [semaphore, condvar, lockfree] }
    repeat: 5
    duration: 10s
```

### 核心图表

1. **吞吐量热力图**：x 轴=生产者数, y 轴=消费者数, 颜色=吞吐量
2. **缓冲区-吞吐量曲线**：展示边际递减拐点
3. **延迟分布直方图**：P50/P95/P99 对比
4. **扩展性曲线**：线程数 vs 吞吐量（理想线性 vs 实际）
5. **缓冲区利用率时序图**：生产者-消费者追逐关系
6. **锁竞争率柱状图**：不同策略 × 不同并发度

---

## 工程价值映射

| 实验发现 | 工程决策 |
|---------|---------|
| 缓冲区存在最优大小 | Kafka partition 数 / 队列深度调优 |
| x:y 比例显著影响吞吐 | 微服务消费者组水平扩缩容策略 |
| 无锁队列高竞争下优势明显 | Disruptor 等高性能队列选型 |
| 负载不对称时缓冲区是关键 | 消息积压时 buffer 与背压权衡 |
| 交换 lock/P 顺序会死锁 | 分布式锁获取顺序规范 |
| 削峰填谷需要合适的缓冲深度 | 突发流量下队列容量规划 |

---

## 验证方式

1. **编译验证**：`make all` 编译通过，无 warning
2. **基础功能**：单生产者单消费者，验证消息不丢、不重复
3. **死锁演示**：运行 deadlock_demo，确认死锁发生
4. **性能测试**：运行一组 buffer_sweep 实验，验证 CSV 输出和图表生成
5. **端到端**：`python scripts/runner.py --config scripts/config/experiments.yaml` 完整运行
