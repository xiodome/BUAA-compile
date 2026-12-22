# 第二阶段：编译优化评测与消融实验验收

验收日期：2026-12-22（北京时间）。

## 1. 阶段目标与实现

在第一阶段工程化与正确性回归的基础上，将已有优化拆为可控配置，建立可复现基准和定量评测，作为后续优化迭代的统一比较依据。本阶段不引入新的优化算法。

- 编译器支持 `--passes none|mem2reg|mem2reg+gvn` 和 `--backend-cleanup on|off`；保留已有 `-O0` 和 `-O1` 的行为。
- 中端采集优化前后 IR 指令计数、load/store、alloca、Phi 和算术指令等统计；后端采集 LRU 淘汰、溢出保存、重载、栈加载及冗余指令消除数量，写入 `--dump-dir` 下的 `metrics.json`。
- 基准集由 10 个有效回归程序和 3 个面向热循环、频繁函数调用、寄存器压力的程序组成，共 13 个程序、14 组输入。
- Python 自动评测工具生成 CSV、JSON、Markdown 报告及逐用例编译和执行证据。每个编译配置重复 3 次；MARS 执行检查预期标准输出并读取 `ic` 动态指令计数。
- CMake 集成 `benchmark-static`、`benchmark` 和 `compiler_benchmark_static` 回归测试。

## 2. 消融配置

| 配置 | 中端 | 后端冗余指令精简 |
|---|---|---|
| baseline | 不启用 Mem2Reg/GVN | 关闭 |
| mem2reg | CFG/SSA 构造、Mem2Reg 及必要的 Phi 消解 | 关闭 |
| gvn | 上述流程 + GVN（包含已有常量与代数化简） | 关闭 |
| full | 同 gvn | 开启 |

所有配置仍执行必要的基本块准备、指令选择及现有 LRU 寄存器分配。GVN 依赖 SSA，不设计 GVN-only 配置。第一组对比衡量的是综合 CFG/SSA 流程的收益，并非孤立 Mem2Reg 的收益。旧版 `-O0` 默认开启后端精简，因此不等于实验的 baseline。

## 3. 实际评测结果

最终一次完整评测：52/52 个编译配置通过（156 次编译，3 次重复的静态指标一致），56/56 次 MARS 运行输出与预期完全一致。四组共同比较的有效程序和输入分别为 13 个、14 组，无失败。

| 配置 | IR 指令 | IR load/store | MIPS 静态指令 | MIPS 静态 lw/sw | MARS 动态指令 | LRU 淘汰 | 溢出保存/重载 | 编译耗时中位数之和(ms) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| baseline | 401 | 148 | 629 | 175 | 3272 | 0 | 0/0 | 1062.497 |
| mem2reg | 215 | 8 | 531 | 83 | 2890 | 5 | 5/5 | 1118.957 |
| gvn | 210 | 8 | 525 | 83 | 2836 | 5 | 5/5 | 1132.863 |
| full | 210 | 8 | 485 | 77 | 2571 | 5 | 5/5 | 1124.553 |

| 顺序消融 | IR 指令减少 | MIPS 静态指令减少 | MIPS 静态 lw/sw 减少 | MARS 动态指令减少 |
|---|---:|---:|---:|---:|
| baseline → mem2reg | 46.38% | 15.58% | 52.57% | 11.67% |
| mem2reg → gvn | 2.33% | 1.13% | 0.00% | 1.87% |
| gvn → full | 0.00% | 7.62% | 7.23% | 9.34% |
| baseline → full | 47.63% | 22.89% | 56.00% | 21.42% |

完整优化还将 IR load/store 从 148 降至 8（减少 94.59%）。在本基准上，每组输入的 full 动态指令数均低于 baseline。后端精简合计消除 3 条调用保存、3 条调用恢复和 34 条落空跳转指令。

### 观察与后续优化方向

- Mem2Reg 所属的 CFG/SSA 流程带来最大的静态 IR 减少；GVN 和后端精简进一步降低静态与动态指令数。
- 寄存器压力用例的 IR 指令从 141 降至 57，MIPS 静态指令从 175 降至 128，MARS 动态指令从 176 降至 129，但 LRU 淘汰、溢出保存和对应重载均由 0 增至 5。这些编译期事件提示 SSA 优化后的寄存器压力问题，适合下一步研究基于活跃变量分析、干涉图和图着色的寄存器分配。
- full 的编译耗时中位数之和比 baseline 约高 5.84%。该时间包含进程启动、文件输出和完整编译，易随机器负载变化，不能归因到单一优化器。

统计范围：IR 指令排除标签并在 SSA Phi 消解前计数；MIPS 静态指令含伪指令，`lw/sw` 为生成文本中的静态访存指令数；MARS `ic` 是指定输入下执行的基本指令数，包含伪指令展开，不等于实际硬件运行时间或动态访存次数。溢出计数是编译期发射事件，而非运行时事件计数。本阶段是小规模、确定性工程基准，结果不能外推为所有 SysY 程序或真实硬件的性能提升。

## 4. 回归验收

最终构建后执行 `ctest --test-dir build --output-on-failure --parallel 2`，3/3 个测试套件通过：

| 测试套件 | 验收结果 |
|---|---|
| `compiler_regression` | 42/42 项静态回归检查通过 |
| `compiler_benchmark_static` | 52/52 个基准编译配置通过 |
| `compiler_mars` | 22/22 次第一阶段 MARS 输出回归通过 |

远程 GitHub Actions 本阶段未运行；上述均为本机实际验收。

## 5. 复现命令

在已有第一阶段 CMake 构建目录且已配置 MARS 的情况下：

```powershell
cmake --build build
ctest --test-dir build --output-on-failure
cmake --build build --target benchmark
```

也可直接运行完整评测（根据本机安装路径调整）：

```powershell
python benchmarks/run_benchmarks.py --compiler build/bin/Compiler.exe --mars-jar "D:/tools/Mars.jar" --java "C:/Program Files/Java/jdk-17/bin/java.exe" --repeats 3 --jobs 4 --timeout 60
```

没有配置 MARS 时，`cmake --build build --target benchmark-static` 单独执行静态评测，不代表运行验收。新构建目录可在 CMake 配置时传入 `-DMARS_JAR` 和 `-DMARS_JAVA`，详见根目录 README。

## 6. 评测证据

- [汇总报告](../benchmarks/results/phase2/report.md)
- [编译结果 CSV](../benchmarks/results/phase2/compile.csv)
- [执行结果 CSV](../benchmarks/results/phase2/execution.csv)
- [结构化结果及元数据](../benchmarks/results/phase2/summary.json)（含编译器、MARS 与基准源文件 SHA-256）
- [指标定义与实验协议](../benchmarks/README.md)

`benchmarks/results/phase2/` 保存本次完整评测的四份报告快照。原始编译产物、输入输出和日志保留在本地忽略目录 `build/benchmarks/phase2-final/artifacts/`；快照 CSV 中的 `artifacts/` 路径相对于原始评测目录，不将生成物一并纳入版本库。再次运行会创建独立结果目录。
