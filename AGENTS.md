# Repository Guidelines

## 项目结构

### `src/`

- `src/main.c`
  - `producer_consumer` 的命令行入口
  - 当前为占位实现
- `src/core/`
  - `src/core/buffer.h`
    - 定义 `ring_buffer_t`
    - 声明 `ring_buffer_init`
    - 声明 `ring_buffer_put`
    - 声明 `ring_buffer_get`
    - 声明 `ring_buffer_destroy`
  - `src/core/buffer.c`
    - 实现环形缓冲区
    - 当前已完成基本初始化
    - 当前已完成满缓冲区检测
    - 当前已完成空缓冲区检测
    - 当前已完成 `head` 与 `tail` 环绕推进
    - 当前已完成 `count` 的原子增减
  - `src/core/sync.h`
    - 定义 `sync_ops_t`
    - 声明 `sync_semaphore_create`
    - 声明 `sync_condvar_create`
    - 声明 `sync_lockfree_create`
  - `src/core/sync_semaphore.c`
    - `semaphore` 同步策略实现文件
    - 当前为占位实现
  - `src/core/sync_condvar.c`
    - `condvar` 同步策略实现文件
    - 当前为占位实现
  - `src/core/sync_lockfree.c`
    - `lockfree` 同步策略实现文件
    - 当前为占位实现
- `src/workload/`
  - `src/workload/workload.h`
    - 定义 `workload_ops_t`
    - 声明 `workload_msg_queue_init`
  - `src/workload/wl_msg_queue.c`
    - 消息队列负载实现文件
    - 当前为占位实现
- `src/metrics/`
  - `src/metrics/metrics.h`
    - 定义 `metrics_t`
    - 声明 `metrics_init`
    - 声明 `metrics_record`
    - 声明 `metrics_percentile`
    - 声明 `metrics_export_csv`
    - 声明 `metrics_destroy`
  - `src/metrics/metrics.c`
    - 指标采集实现文件
    - 当前为占位实现
  - `src/metrics/reporter.c`
    - 汇总报告导出实现文件
    - 当前为占位实现
- `src/deadlock/`
  - `src/deadlock/deadlock_demo.c`
    - `deadlock_demo` 可执行程序入口
    - 当前为占位实现

### `tests/`

- `tests/test_buffer.c`
  - `ring_buffer_t` 单元测试
  - 覆盖基本入队与出队
  - 覆盖满缓冲区检测
  - 覆盖空缓冲区检测
  - 覆盖 `wrap-around`
  - 覆盖 `capacity=1` 边界
- `tests/test_sync.c`
  - 同步策略正确性测试
  - 覆盖 `semaphore`
  - 覆盖 `condvar`
  - 覆盖 `lockfree`
  - 使用 `ThreadSanitizer`
  - 验证 1P1C 场景
- `tests/test_metrics.c`
  - `metrics` 模块单元测试
  - 覆盖分位数计算
  - 覆盖 CSV 导出
- `tests/test_main_cli.sh`
  - CLI 参数矩阵测试脚本
  - 检查默认参数运行
  - 检查三种同步参数
  - 检查并发参数组合
  - 检查 `--help`
  - 检查非法参数退出码
  - 检查 CSV 输出有效性

### `scripts/`

- `scripts/runner.py`
  - 批量实验执行入口
  - 当前为占位实现
- `scripts/analyze.py`
  - 实验结果分析入口
  - 当前为占位实现
- `scripts/visualize.py`
  - 实验结果可视化入口
  - 当前为占位实现
- `scripts/config/`
  - `scripts/config/experiments.yaml`
    - 实验配置文件
    - 当前仅包含空的 `experiments`

### `results/`

- `results/raw/`
  - 原始实验输出目录
- `results/figures/`
  - 图表输出目录

## 构建与测试

### 构建命令

| 命令 | 说明 |
|---|---|
| ```bash\nmake\n``` | 编译 `producer_consumer`、`deadlock_demo` 和全部测试二进制 |
| ```bash\nmake build/tests/test_buffer\n``` | 只编译 `tests/test_buffer.c` 对应测试二进制 |
| ```bash\nmake clean\n``` | 清理 `build/`、`producer_consumer`、`deadlock_demo` |

### 运行测试的注意事项

- 当前测试编译参数包含 `-fsanitize=thread`
- `ThreadSanitizer` 运行时依赖稳定的地址空间布局
- 测试阶段需要使用 `setarch "$(uname -m)" -R` 关闭 ASLR
- `make test` 已经内置了 `setarch "$(uname -m)" -R`
- **不要直接执行 `build/tests/test_buffer`**
- **不要直接执行其他 `build/tests/*` 测试二进制**
- **直接运行可能触发 `ThreadSanitizer: unexpected memory mapping`**

| 场景 | 正确做法 | 错误做法 |
|---|---|---|
| 运行全部测试 | ```bash\nmake test\n``` | ```bash\nfor test_bin in build/tests/*; do "$test_bin"; done\n``` |
| 运行 `buffer` 单测 | ```bash\nsetarch "$(uname -m)" -R build/tests/test_buffer\n``` | ```bash\nbuild/tests/test_buffer\n``` |
| 先编译再运行 `buffer` 单测 | ```bash\nmake build/tests/test_buffer\nsetarch "$(uname -m)" -R build/tests/test_buffer\n``` | ```bash\nmake build/tests/test_buffer\nbuild/tests/test_buffer\n``` |

### 分析脚本

- `scripts/runner.py`
  ```bash
  python3 scripts/runner.py
  ```
- `scripts/analyze.py`
  ```bash
  python3 scripts/analyze.py
  ```
- `scripts/visualize.py`
  ```bash
  python3 scripts/visualize.py
  ```

## 代码风格

### C 代码规范

- 使用 4 空格缩进
- 大括号独占新行
- 维持现有函数声明风格
- 使用 `int main(int argc, char **argv)` 风格
- 函数名使用 `snake_case`
- 变量名使用 `snake_case`
- 类型名使用 `snake_case`
- 公共接口放在对应的 `.h` 文件中

### 模块组织

- 环形缓冲区接口放在 `src/core/buffer.h`
- 环形缓冲区实现放在 `src/core/buffer.c`
- 同步策略接口放在 `src/core/sync.h`
- 同步策略实现文件保持 `sync_<strategy>.c` 命名
- 业务负载接口放在 `src/workload/workload.h`
- 指标采集接口放在 `src/metrics/metrics.h`
- CLI 入口放在 `src/main.c`

### 修改准则

- 只改与当前任务直接相关的代码
- 不顺手重排无关代码
- 不顺手修改无关注释
- 不顺手调整无关格式
- 保持修改局部
- 保持修改可追踪
- 自己引入的无用变量必须清理
- 自己引入的无用函数必须清理
- 自己引入的无用头文件必须清理
- 预先存在的无关死代码不要删除

## 测试规范

- 为每个新增模块补充对应的 `tests/test_<module>.c`
- 优先覆盖边界条件
- 优先覆盖错误输入
- 优先覆盖并发场景
- CLI 相关改动必须同步更新 `tests/test_main_cli.sh`
- 提交前至少执行以下命令
  ```bash
  make test
  ```
- 只验证 `buffer` 模块时可执行以下命令
  ```bash
  make build/tests/test_buffer
  setarch "$(uname -m)" -R build/tests/test_buffer
  ```
- 改动影响 CSV 导出时需要补跑相关脚本
- 改动影响分析流程时需要补跑相关脚本
- 补跑分析流程后需要检查 `results/raw/`
- 补跑分析流程后需要检查 `results/figures/`

## 提交与 Pull Request

### Commit 规范

- 保持单一主题
- 使用现在时
- 直接描述结果
- 历史中已存在的提交风格
  - `Implement a ring buffer`
  - `测试脚本；修复接口`
  - `项目框架，已通过编译`

### PR 规范

- 说明改动目的
- 说明影响模块
- 列出验证命令
- 列出验证结果
- 修改实验输出格式时附示例路径
- 修改图表时附截图或输出路径
