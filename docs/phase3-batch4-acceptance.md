# 第三阶段第四批：T08 寄存器分配策略受控对比实验

本批完成第三阶段最后一项 P0：在同一 SysY 编译器、同一源程序与输入、同一中端 Pass 配置下比较 LRU 与 Graph 两个 MIPS 后端。没有改动已验收的编译器算法或默认 LRU 策略；不开展 P1/P2 优化。实验不是只测有利用例，而是保留全部配对结果、持平和负收益。

## 1. 实验方案与可复现性

| 控制项 | 设置 |
| --- | --- |
| 自变量 | `--regalloc lru` / `--regalloc graph` |
| 分层对照 | `--passes none`、`mem2reg`、`mem2reg+gvn`；分别报告，不跨组汇总 |
| 后端精简 | `--backend-cleanup on`，两策略使用相同设置（各自 lowering 的实际机制仍不同） |
| 工作负载 | 原阶段二的 13 个用例、14 组输入 + Phi 并行交换和真实函数调用压力 2 个用例、3 组输入；共 15 个用例和 17 组输入 |
| 编译次数 | 每配置 3 次，顺序执行，交替 LRU/Graph 顺序，记录中位数（含进程启动、输出和全部编译阶段） |
| 执行方式 | MARS `nc me sm ae1 se1 ic`，4 个并发独立执行任务；检查退出码、标准输出完全一致和唯一正整数动态指令计数 |
| 公平性 | 每对配置检查 `metrics.json` 中的实际 Pass、策略、cleanup，检查前后 IR 计数以及 `llvm_ir.txt`、`mid_end.txt`、优化时 `mem2reg.txt` 的 SHA-256 一致；每个策略重复编译的计数、汇编与 IR 哈希必须一致 |

实际使用当前 Windows 本地 Debug 编译器，以及 `D:/Solfware/MARS-main/Mars.jar`、JDK 17；未修改用户的 MARS Preferences。时间：2026-12-22 17:11（北京时间开始）。编译器、MARS JAR 及各源程序哈希、输入和预期输出记录在 `summary.json`。

Graph 专属的 `large_frame`、`array_call` 边界测试仍由第三批正确性测试覆盖；本实验的新增工作负载在执行前固定为 `phi_parallel_swap` 和 `cross_call_spill`，没有因收益好坏而剔除它们或原用例。

## 2. 工程化实现及验收

- 新增 `benchmarks/run_regalloc_benchmarks.py`，复用阶段二的 MARS 执行、静态汇编统计和 CSV/JSON 输出工具，旧阶段二脚本和数据保留不变。
- 生成逐配置 `compile.csv`、逐输入 `execution.csv`、`summary.json` 和自动化 `report.md`，原始编译/执行的源码、IR、汇编、日志、输入/期望/实测输出及计数保存在独立 `artifacts/` 下。
- 支持 `--passes all|none|mem2reg|mem2reg+gvn`、`--backend-cleanup on|off`、`--compile-only`、`--repeats`、`--jobs` 及独立输出目录。不能覆盖非空实验目录。缺失 MARS 时必须显式选择静态模式，不将静态模式记为执行通过。
- 若某组任一配置编译失败或任一输入输出不匹配，该 Pass 下整个工作负载不进入配对总量；失败明确保留，程序返回非零。汇总测试同时检查零分母、漏项、重复结果键、失败输入排除、各 Pass 互不影响及配置验证。
- 新增 CTest `compiler_regalloc_benchmark_unit`（6 项统计规则/配置验证）和 `compiler_regalloc_benchmark_static`（90 个静态配置），均已通过。新增 CMake targets `benchmark-regalloc-static` 和 `benchmark-regalloc`。

本次正式实验结果：**90/90 个编译配置（270 次编译）、102/102 次 MARS 真实执行通过。** 三组 Pass 各有完整的 15 个匹配工作负载与 17 组匹配输入，零失败，无剔除样本。原阶段二的结果快照未被改写。

最终执行 `ctest --test-dir build --output-on-failure -j 2`，**11/11 套测试全部通过**（139.73 秒），含前几批原有 MARS 正确性测试。另从原始证据目录重新核对 270 次编译的源码/汇编/IR 哈希，102 次 MARS 的输入、期望/实测标准输出与 `ic` 计数，并按最终汇总逻辑重新计算所有统计：全部与快照一致。

## 3. 总体性能数据

以下为 LRU → Graph。同一 Pass 组的动态指令数累加 17 组输入，静态指令/访存累加 15 个工作负载。正的下降比例表示 Graph 的数值更少。

| 中端 Pass | IR 指令（两者同值） | 静态 MIPS 指令 | 静态 LW+SW | 动态指令 | 动态指令下降比例 |
| --- | ---: | ---: | ---: | ---: | ---: |
| none | 532 | 790 → 790 | 267 → 254 | 3339 → 3060 | 8.36% |
| mem2reg | 263 | 665 → 665 | 146 → 145 | 2919 → 2683 | 8.08% |
| mem2reg+gvn（O1） | 258 | 659 → 660 | 146 → 145 | 2865 → 2630 | 8.20% |

三组 Pass 中分别减少 279、236、235 条动态指令。O1 下静态汇编指令略增 0.15%，静态 LW+SW 仅减少 0.68%；所以应使用动态指令总数表述收益，不宣称代码体积或访存普遍显著减少。若只考虑原 13 个阶段二用例，O1 动态总数从 2571 降至 2358（8.28%），与包含新增压力用例的结果方向一致。

O1 下按工作负载比较动态指令：5 个减少、2 个持平、8 个增加。结果受执行路径和输入规模影响，不能由“总量下降 8.20%”推出每个程序都更快。按相同 17 组输入计算，而非各用例百分比的算术平均。

### 3.1 代表性用例（O1，cleanup on）

| 用例 | LRU 动态指令 | Graph 动态指令 | 下降比例 | 静态 LW+SW（LRU → Graph） |
| --- | ---: | ---: | ---: | ---: |
| call_heavy | 623 | 484 | 22.31% | 13 → 10 |
| recursion | 991 | 875 | 11.71% | 12 → 10 |
| cross_call_spill | 132 | 106 | 19.70% | 58 → 38 |
| hot_loop | 425 | 425 | 0% | 10 → 10 |
| phi_parallel_swap | 162 | 166 | -2.47% | 11 → 11 |
| register_pressure | 129 | 157 | -21.71% | 10 → 36 |

`recursion` 与 `call_heavy` 收益主要和调用路径相关。实测 O1 `call_heavy` 的 LRU 在 `jal twice` 周围存在额外调整 `$sp`、保存/恢复寄存器等指令；Graph 以固定出参区传参，不在每次调用前后调整 `$sp`，并让活跃值使用保留颜色或溢出槽。递归函数 `fib` 的 Graph 序言/尾声保存恢复 `$s0` 和 `$s1`，对应保护跨递归调用的值，减少调用点的重复调整与保存。两个路径的 lowering、调度和候选池并不完全相同，因此严格说这是**后端策略整体效果**，不是仅隔离 Simplify/Select 算法本身的因果实验。

`cross_call_spill` 中 Graph 虽然新增 3 次静态 spill store 和 3 次 reload（LRU 为 0/0），但原 LRU 在 `jal bump` 处额外保存恢复多条寄存器，最终 Graph 总静态 LW+SW 为 38（原 58），动态执行指令下降 19.70%。这说明单看溢出数无法决定端到端收益。

`hot_loop` 的结果没有变化，Phi 仍通过栈槽传输，说明全局着色不自动消除既有 Phi lowering 的访存成本。

### 3.2 高压力负收益与机制分析

| 指标（O1） | LRU | Graph |
| --- | ---: | ---: |
| register_pressure 静态 spill store | 5 | 18 |
| register_pressure 静态 spill reload | 5 | 18 |
| register_pressure 静态 LW+SW | 10 | 36 |
| 全部用例静态 spill store | 5 | 21 |
| 全部用例静态 spill reload | 5 | 21 |

高压力用例连续调用 `getint()` 27 次，随后求和。Graph 构图保守地把所有 `LLVM__CALL`（含库函数）视为跨调用边界，跨调用活跃值只允许 `$s0–$s7`；原 LRU 利用更大的 25 寄存器候选池及其已有调用逻辑。当前 Graph 总候选池为 16 个，保留降低临时寄存器，且使用保守干涉关系；这是 O1 压力用例 Graph 产生 18 个最终溢出虚拟值的重要原因。该机制分析基于源码及原始汇编，并非逐项关闭约束的独立消融，因此不能将全部退化归于单一原因。

全套 O1 Graph 指标为 157 个着色虚拟值、21 个最终溢出虚拟值、5/5 个 `$s` 保存/恢复静态指令、29/16 个 Phi 保存/加载静态指令。LRU 统计 5 次寄存器淘汰事件。LRU 淘汰事件与 Graph 未着色虚拟值数不是同一定义，不直接计算“淘汰减少百分比”。Graph 的 0 次 LRU 淘汰不表示无溢出。总 LW+SW 已包含各类静态访存，不应把子指标重复相加。

### 3.3 编译耗时（仅辅助参考）

每个用例三次编译的中位数之和（ms）：none 1144.399 → 1017.810；mem2reg 1132.984 → 1152.102；O1 1177.965 → 1145.688。数据含进程启动、IR 输出及代码生成，受机器状态和文件 I/O 影响；没有统计显著性分析，也不是优化算法独立耗时。不得表述为编译器普遍提速或 MIPS 实际运行时间改善。

## 4. 留存结果与复现

此次完整原始证据目录：`build/regalloc-benchmarks/phase3-t08/`（Git 忽略，含 270 次编译的生成文件及 102 次运行的日志）。提交候选的轻量结果快照：[`benchmarks/results/phase3/`](../benchmarks/results/phase3/)；复制前后核对四个文件的 SHA-256 一致：

- [自动化实验报告](../benchmarks/results/phase3/report.md)
- [逐配置静态与编译耗时 CSV](../benchmarks/results/phase3/compile.csv)
- [逐输入 MARS 动态计数 CSV](../benchmarks/results/phase3/execution.csv)
- [完整统计及元数据 JSON](../benchmarks/results/phase3/summary.json)

本地执行：

```powershell
cmake --build build --parallel 4
ctest --test-dir build -R compiler_regalloc_benchmark --output-on-failure
cmake --build build --target benchmark-regalloc
```

静态检查（不等于实际执行）：

```powershell
cmake --build build --target benchmark-regalloc-static
```

或者使用直接命令复现实验，新运行会使用时间戳目录，不覆盖上一次：

```powershell
python benchmarks/run_regalloc_benchmarks.py --compiler build/bin/Compiler.exe --mars-jar "D:/Solfware/MARS-main/Mars.jar" --java "C:/Program Files/Java/jdk-17/bin/java.exe" --passes all --backend-cleanup on --repeats 3 --jobs 4
```

## 5. 第三阶段结论与简历建议

完成 P0 T01–T08：现有机制梳理、活跃变量分析、干涉图、图着色、真实代码生成、spill/call/Phi 处理、双策略正确性回归及对照实验。结合被调函数寄存器保护与固定栈帧降低了部分重复调用路径的动态指令。实验不足是当前候选池、保守跨调用约束和负收益场景未精化；保留默认 LRU 有助于兼容已验收行为。

简历可据实描述：实现基于活跃变量分析与干涉图的乐观图着色寄存器分配，完善溢出、Phi 降低及跨调用保护；构建 LRU/Graph 受控实验，在 15 个工作负载、17 组输入的 O1 配置下，MARS 动态指令总数由 2865 降至 2630（8.20%），三种中端配置共 102 次真实执行验证全部通过。面试时主动说明高压力用例退化与两条后端路径的差异，不写为“运行耗时降低 8.20%”或普遍性能提升。

后续 P1 候选（本批不实现）：优先精化库函数实际 clobber 与跨调用候选限制，其次考虑溢出代价（频次/循环权重）、move coalescing/并行复制消除，再考虑 DCE 等扩展。当前已形成可复现最小闭环，建议先验收并用于简历，不为了追求单个更漂亮的百分比不断扩大任务范围。

未进行 Git 提交或推送，未运行远程 GitHub Actions。
