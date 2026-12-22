# 第三阶段第三批验收：图着色分配后端接入

范围：P0 的 T05–T07。本批在已验收的活跃变量分析、干涉图和着色计划基础上实现实际 MIPS lowering、溢出与函数调用保护、可切换分配策略和回归测试。不修改默认 LRU 策略，不开展 T08 的正式性能对比或 DCE 等 P1/P2 工作。

## 1. 实现内容

| 任务 | 内容 | 验收依据 |
| --- | --- | --- |
| T05 | 图着色结果接入 MIPS 后端 | `MIPS/graphGenerate.c` 使用同一后端 IR，逐函数分析、构图、着色并按虚拟寄存器映射实际发射指令；不依赖 LRU 队列 |
| T06 | 栈帧、溢出、Phi 与函数调用 | 独立栈槽、实际 `sw`/`lw`；跨调用值仅允许 `$s0–$s7` 或溢出；被调函数保存/恢复实际使用的 `$s` 寄存器及 `$ra`；Phi 边保存、入口加载、条件边隔离 |
| T07 | 策略切换与正确性回归 | `--regalloc lru\|graph`；默认 LRU；与三种中端 Pass 配置独立组合；CMake/CTest 集成；真实 MARS 执行验证 |

### 1.1 代码生成链路

`Mips()` 初始化原有后端基本块 → 根据 CLI 选择 LRU 或 graph → graph 每个函数调用 `analyzeLiveness`、`buildInterferenceGraph`、`colorInterferenceGraph` → 构建固定栈帧 → 生成序言、基本块、尾声 → 共用 MIPS 格式化和最终顺序跳转精简。

图着色后端使用 `$t0–$t7`、`$s0–$s7` 作为候选池；`$t8`、`$t9`、`$v1` 用作降低过程中的临时量，`$k1` 用于大偏移地址，避免与着色结果发生冲突。普通局部变量、指针值和 Phi 结果按实际颜色或溢出槽访问，alloca 代表的对象不参与着色。未分配颜色的虚拟值拥有固定、非重叠的 spill slot，读写时显式发射 `lw`、`sw`。不采用迭代溢出代码插入后重新构图的方案，而采用预留临时寄存器直接完成降低。

### 1.2 栈帧与调用约定

从当前函数调整后的 `$sp` 向高地址依次布局：最大的出参区、alloca 对象、Phi 独立传输槽、溢出槽、被调用者保存区及 `$ra` 保存区（main 不保存调用者状态）、对齐填充。总大小按 8 字节对齐；大偏移通过 `li` 与 `addu` 构造地址。

- 延续本编译器自定义的逆序栈传参约定，调用时将参数写入固定出参区，避免在调用周围反复移动栈指针。函数入口从调用者出参区对应偏移加载实际入口活跃参数；`$v0` 返回结果。
- `$t` 候选寄存器不承载跨调用存活值；跨调用 `$s` 值由被调函数保护，必要时使用溢出槽。main 以 MARS syscall 10 结束。
- 延续已经降低的 Phi 表示：前驱边将所有来源写入独立传输槽，目标块再加载 Phi 结果；不同槽确保交换等并行复制场景不会覆盖尚需读取的来源。条件分支仅执行被选边的传输指令。
- `--backend-cleanup off` 关闭共享的顺序跳转精简；graph 不使用 LRU 的调用保存/恢复优化计数。

这不是标准 MIPS ABI，也不是任意 LLVM IR 的通用代码生成器；支持当前 SysY 前端生成的 IR 与 MARS 默认无延迟分支执行模型。

## 2. CLI 与输出

```powershell
.\build\bin\Compiler.exe examples/demo.sy -O1 --regalloc graph --dump-liveness --dump-regalloc -o build/graph-demo/program.s --dump-dir build/graph-demo/ir --error-file build/graph-demo/error.txt
.\build\bin\Compiler.exe examples/demo.sy -O1 --regalloc lru -o build/lru-demo/program.s --dump-dir build/lru-demo/ir --error-file build/lru-demo/error.txt
Get-Content build/graph-demo/ir/metrics.json
```

`--regalloc` 不改变中端 Pass；最后一个分配器设置生效，缺少参数或非法策略返回 2。`--dump-regalloc` 仍是独立的分析报告选项，报告的 `mode: analysis-only` 表示报告本身为计划；是否实际使用 graph 以 `metrics.json.regalloc` 为准。无 dump 时 graph 仍执行同一着色和发射过程。

新增计数：

| 字段 | 定义 |
| --- | --- |
| `regalloc` | 本次实际启用的分配器 |
| `graph_colored_values` / `graph_spilled_values` | 全部函数中计划着色 / 最终未着色的虚拟值个数 |
| `spill_stores` / `spill_reloads` | 发射的溢出保存 / 重载静态指令个数 |
| `graph_callee_save_stores` / `graph_callee_save_restores` | graph 被调函数中实际发射的 `$s` 保存 / 恢复静态指令数，不计 `$ra` |
| `graph_phi_stores` / `graph_phi_loads` | Phi 边传输与目标块加载的静态指令数，不计 spill |

保持 schema_version=1 和第二阶段原指标字段，新增字段不改变默认 LRU 的既有计数口径。LRU 下 graph 专属计数均为 0。`register_evictions` 是 LRU 淘汰事件；graph 不运行 LRU 队列，故为 0，不代表 graph 没有溢出。

实际样例（O1，graph，cleanup on）：

| 工作负载 | 着色值 | 溢出值 | spill sw | spill lw | Phi sw/lw | callee-save sw/lw |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `examples/demo.sy` | 19 | 0 | 0 | 0 | 4/2 | 1/1 |
| `benchmarks/register_pressure.sy` | 36 | 18 | 18 | 18 | 0/0 | 0/0 |

上述为发射阶段静态指标，不能等同于运行时指令数、动态访存或真实耗时。

## 3. 测试与验收

本地已成功构建。六套原有静态/算法测试及新增 `compiler_regalloc_integration` 合计 7/7 套通过；原有阶段二静态基准仍保留。原 `compiler_mars` CTest 单独复跑通过（22/22 次实际执行）。另用本机 MARS 直接执行专门的双策略回归，91/91 个配置通过，101/101 次真实执行输出与预期完全一致。随后再次运行新增静态 CTest，验证补充的无 dump 等价性断言通过。以上为分组执行，未将九套 CTest 作为一次完整命令重新执行。

| 用例组 | 编译配置 | MARS 执行 |
| --- | ---: | ---: |
| 13 个原有用例 × 3 种 Pass × 2 种策略 | 78 | 84 |
| 4 个 graph 专项 × 3 种 Pass | 12 | 15 |
| Phi 专项关闭 cleanup | 1 | 2 |
| 合计 | 91 | 101 |

专项包括：Phi 循环变量交换（奇偶迭代）、全局和局部数组递归传参、10 个保持跨真实函数调用活跃的值和多参数调用（检查实际溢出与重载）、9000 元素大栈对象的地址计算。额外断言两个策略的中端 IR 指标一致、实际着色/溢出计数与计划一致、递归触发 `$s` 保存恢复、Phi 传输实际发生、默认及最后选择器行为正确、非法 CLI 返回错误。

复现命令（仓库根目录）：

```powershell
cmake --build build --parallel 4
ctest --test-dir build -R compiler_regalloc --output-on-failure
ctest --test-dir build --output-on-failure
```

如果 CMake 没有配置 MARS，可以按实际位置配置后再运行：

```powershell
cmake -S . -B build -DMARS_JAR="D:/Solfware/MARS-main/Mars.jar" -DMARS_JAVA="C:/Program Files/Java/jdk-17/bin/java.exe"
cmake --build build --parallel 4
```

也可直接运行：

```powershell
python tests/run_regalloc_tests.py --compiler build/bin/Compiler.exe --mars-jar "D:/Solfware/MARS-main/Mars.jar" --java "C:/Program Files/Java/jdk-17/bin/java.exe" --jobs 4
```

未配置 MARS 时 CTest 只启用静态 regalloc 测试（真实执行不可据此认定通过）；本次实际使用本地 JAR 和 JDK 执行，未修改用户的 MARS Preferences。

## 4. 当前限制和后续任务

- 默认仍为 LRU，以保留已验收的兼容行为；本批不把新策略默认切换为 graph。
- 为保持第二批图着色算法的正确性基线，仍将库函数调用视为保守调用边界，干涉约束和启发式未精化；这可能导致额外溢出。Phi 使用独立栈槽也带来访存开销。
- 不能将本批的正确性回归当作图着色性能提升的证据。T08 应固定输入、固定中端 Pass 和后端 cleanup，比较 LRU/Graph 的实际静态、动态指令数和溢出行为，明确负收益或持平场景，保留原始数据。
- 未执行 Git 提交或推送，未运行远程 GitHub CI。未修改前两阶段的历史验收报告和 benchmark 结果。
