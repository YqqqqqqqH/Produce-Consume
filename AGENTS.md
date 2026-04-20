# Repository Guidelines

## 项目结构与模块组织
核心代码位于 `src/`。`src/core/` 放环形缓冲区与同步策略实现，`src/workload/` 放业务负载定义，`src/metrics/` 负责指标采集与导出，`src/deadlock/` 保留死锁演示程序，`src/main.c` 负责命令行入口与组件组装。测试位于 `tests/`，其中 `test_buffer.c`、`test_sync.c`、`test_metrics.c` 是 C 单元测试，`test_main_cli.sh` 用于 CLI 参数矩阵验证。批量实验与分析脚本位于 `scripts/`，配置在 `scripts/config/experiments.yaml`，实验输出默认写入 `results/raw/` 和 `results/figures/`。

## 构建、测试与开发命令
运行 `make` 会编译 `producer_consumer`、`deadlock_demo` 和全部测试二进制。运行 `make test` 会先完整构建，再执行 C 测试与 `bash tests/test_main_cli.sh`；当前测试通过 `-fsanitize=thread` 构建，并在测试阶段使用 `setarch "$(uname -m)" -R` 关闭 ASLR。运行 `make clean` 可清理 `build/` 目录及生成的可执行文件。分析脚本入口为 `python3 scripts/runner.py`、`python3 scripts/analyze.py`、`python3 scripts/visualize.py`；新增脚本时保持这一类直接可执行入口风格。

## 代码风格与命名约定
C 代码使用 4 空格缩进，大括号独占新行，沿用仓库现有风格，例如 `int main(int argc, char **argv)` 与 `ring_buffer_t`。函数、变量、文件名统一使用 `snake_case`，公共接口放在对应 `.h` 文件中；同步策略继续保持 `sync_<strategy>.c` 这一命名模式。提交时不要顺手重排无关代码，修改应尽量局部、可追踪。

## 测试规范
为每个新增模块补充对应的 `tests/test_<module>.c`，优先覆盖边界条件、错误输入和并发场景。CLI 相关改动应同步更新 [tests/test_main_cli.sh](/home/felix/den/produce_consume/tests/test_main_cli.sh)。提交前至少执行 `make test`；如果改动影响 CSV 导出或分析流程，也应补跑相关 Python 脚本并检查 `results/` 输出是否合理。

## 提交与 Pull Request 规范
当前提交历史以简短中文动词短语为主，例如“项目框架，已通过编译”“测试脚本；修复接口”。后续提交建议保持单一主题、使用现在时、直接描述结果。PR 应说明改动目的、影响模块、验证命令与结果；若修改实验输出格式或图表，请附上示例路径或截图。
