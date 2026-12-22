# 第三阶段第一批：现有机制分析与活跃变量分析

范围：P0 的 T01（现有寄存器分配机制分析）和 T02（活跃变量分析）。本批只建立分析能力与验收基线，不引入干涉图、图着色或新的寄存器分配策略，也不修改原 LRU 代码生成逻辑。

## 1. T01：现有 MIPS 后端分析

### 1.1 当前代码链路

| 位置 | 职责 |
|---|---|
| `Mid-end/Mid-end.c` / `LLVMOptimizeTools.c` | 基本块准备、可达性/SSA/GVN、Phi 降低和后端 IR 交换 |
| `MIPS/mipsTools.c: initialText / initialMipsBasicBlock` | 建立每个函数的后端 IR 基本块，过滤已有 CFG 判定的不可达块（O1）及部分无前驱块 |
| `MIPS/mipsTools.c: initialVirtReg / initialAramsOffset` | 初始化虚拟寄存器状态、静态引用计数及栈帧参数位置 |
| `MIPS/physRegAlloca.c` | LRU 空闲/繁忙双链队列、物理寄存器映射和溢出重载 |
| `MIPS/mipsGenerate.c` | 遍历 IR 生成实际指令、处理函数调用、Phi 边保存和块入口加载 |
| `MIPS/mips.c` | 输出 MIPS 文本以及原有顺序跳转精简 |

### 1.2 LRU 和栈分配

现实现为每个函数初始化一份物理寄存器队列，并非每个基本块重新分配。25 个可分配寄存器为 $t0–$t9、$s0–$s7、$a1–$a3、$k0、$gp、$ra、$fp。$zero、$at、$v0、$v1、$a0、$k1 和 $sp 不在此队列中，其中部分用于零值、返回值、系统调用、临时量或栈指针。

1. `getPhysRegNum` 查找虚拟寄存器既有映射，命中后将物理寄存器放到繁忙队列最近使用端。
2. 映射不存在时，`allocaPhysReg` 优先取空闲寄存器；全部占用则淘汰最久未使用的寄存器。
3. 淘汰时分配栈槽并发射 sw（非 isConst 值）；之后需要该值时，根据栈偏移发射 lw。
4. `flushWastedReg` 递减静态 `leftCall` 引用次数，计数归零后回收物理寄存器。这不是基于 CFG 的活跃变量分析；分支路径和循环回边不直接由该计数表达。
5. 初始栈帧由虚拟寄存器数量、额外保留空间和数组空间估算；`allocaOffset` 进行四字节对齐的线性栈槽分配。局部 alloca 产生的地址代表栈对象，不应直接按照普通可着色临时量处理。

### 1.3 函数调用及 Phi

当前采用编译器自定义的栈传参约定：调用前保存繁忙寄存器，参数按逆序偏移写入调用临时栈区，jal 后恢复参数和寄存器；被调函数序言保存 $ra，尾声恢复 $ra 和 $sp，$v0 传递返回值。部分调用保存/恢复指令由第二阶段后端精简逻辑消除。由于队列甚至包含 $ra、$gp 等特殊寄存器，后续图着色必须重新明确可用颜色集合、保留寄存器及跨调用的存活值，而不能直接假定完整遵循通用 MIPS ABI。

Phi 降低后，`exchangeMergedBasicBlock` 在目标块保留一个仅含目标 ID 的 LLVM__PHI，后端将其生成 lw；`eliminatePhi` 将每条前驱边的来源和值写入 BR 的附加字段，后端 `MovesToMipsIns` 在对应边向 Phi 私有栈槽发射 sw。故该 Phi 是“边保存、块入口加载”，而非仍带多前驱操作数的 SSA Phi；边的 Phi 目标是栈目的地，不是前驱边的虚拟寄存器定义。后续 graph 分配还需独立验证并行复制和调用约束。

本次源码审查指出的风险（静态引用次数、特殊寄存器、栈槽容量、当前 Phi/调用 lowering 约束）只作为下一批设计输入，不在本批改变既有行为。

## 2. T02：活跃变量分析实现

新增 `MIPS/liveness.c/.h`，提供 `analyzeLiveness` / `freeLiveness` 等只读接口。分析对象是 `initialMipsMoudle` 初始化后、`MIPSGenerate` 前的实际 MIPS 后端 IR；分析不读写物理寄存器映射、LRU 队列或统计计数。

### 2.1 语义

- 集合以函数内虚拟寄存器 ID 为元素，使用动态 uint64_t 位集合。分析覆盖后端选中的所有块，并独立标记从入口可达的块；不可达块可能仍被后端输出，不参与入口的虚假路径传播。
- 由实际 BR 终结指令构建边；RET 无后继；常量条件只建立实际跳转边，避免使用优化前旧 CFG 的过时后继。块索引取后端块数组下标，标签单独保存。
- 按 opcode 区分 USE/DEF：算术/比较/load/GEP/zext 定义结果并读取局部操作数；alloca 定义地址；store 使用值和地址而不定义虚拟寄存器；有返回值的 call 定义结果且使用实际参数，void call 无结果；RET 使用返回值；常量、标签、全局符号不进入局部集。参数在函数入口隐式提供，未人工写入入口 DEF。
- 已降低的 Phi 指令定义其加载结果。BR 附加的 Phi 数据拆成边 USE（本地来源）及 phi_destinations（已保存的栈目标，非虚拟寄存器 DEF）；无定义来源（-1）不发射保存，常量来源没有虚拟寄存器 USE。
- `stack_slots` 单独标出 alloca ID；地址仍可出现在逻辑活跃集合中，但后续统计物理寄存器压力、建干涉图时须按实际 lowering 排除栈对象/预留值。

### 2.2 逆向不动点算法

对普通块按指令正向计算：

```text
USE[B] = 在块中第一次定义之前读取的值
DEF[B] = 在块中定义的值
```

针对边保存形式，定义：

```text
EDGE_LIVE[B,S] = IN[S] ∪ EDGE_USE[B,S]
OUT[B] = ∪ EDGE_LIVE[B,S]     (S 为实际后继)
IN[B] = USE[B] ∪ (OUT[B] - DEF[B])
```

从全空集合开始，按逆块序反复求解直至不变；无后继块 OUT 为空。边来源值保留在边而非目标块 USE 中。

当块集合收敛后，按指令逆序求解：

```text
OUT[last_instruction] = OUT[B]
OUT[i] = IN[i+1]
IN[i] = USE[i] ∪ (OUT[i] - DEF[i])
```

终结 BR 的 OUT 是各条可走边活跃集合的并集（分支条件已消耗、Phi 边保存尚需凭借来源值）；其 IN 另外包含分支条件。后续图构建应使用独立边记录，避免把互斥边上所有来源简单当作同时实际消耗的操作数。

复杂度：设 B 为块数、E 为边数、I 为指令数、W 为位集合机器字数，每轮固定点求解 O((B+E)W)，指令回推 O(IW)，集合存储 O((B+E+I)W)。另有标签到块索引的线性查找（小型当前基准适用）。暂未使用工作列表或稀疏集合优化。

### 2.3 JSON 产物与示例

通过 `--dump-liveness` 明确启用分析，不启用时保留原性能评测路径。用新输出目录执行：

```powershell
.\build\bin\Compiler.exe examples/demo.sy -O1 --dump-liveness -o build/liveness-demo/program.s --dump-dir build/liveness-demo/ir --error-file build/liveness-demo/error.txt
```

在 `build/liveness-demo/ir/liveness.json` 中按函数查看 register_limit、parameter_count、stack_slots、iterations、blocks、edges、instructions；所有集合按 ID 排序。register_limit 与现有后端分配的虚拟寄存器数组容量一致（包含额外保留的 128 项），不代表全部 ID 均实际使用。索引为后端块/块内指令下标，包含标签，非源代码行号。

本次示例实测：sum 函数 3 块、9 条 IR（含标签），2 轮收敛；main 函数 4 块、30 条 IR（含标签），3 轮收敛。main 的循环回边 2→1 上 edge USE={9,10}，Phi 栈目标={4,5}；块 2 IN={0,4,5}，OUT={0,9,10}，将回边来源与块 1 的 Phi 定义正确区分。

## 3. 专项验收

- `tests/liveness_unit.c`：4 个手算夹具、6 种情形（直线跨位集合区间及函数调用，双条件 Phi 边、常量条件、未定义 Phi 来源，循环回边，内存/void call）。逐集合精确核对。
- `tests/run_liveness_tests.py`：13 个基准程序分别在 none、mem2reg、mem2reg+gvn 配置运行，共 39 个分析配置，独立 Python set 固定点和反向逐指令计算复核；每种配置的开启/关闭分析产物 MIPS assembly、metrics.json 逐字节一致。共 78 次编译。
- 新增 CTest 测试 `compiler_liveness_unit`、`compiler_liveness_integration`，使用同一 CMake 构建入口自动执行。

```powershell
cmake --build build
ctest --test-dir build -R compiler_liveness --output-on-failure
ctest --test-dir build --output-on-failure
```

本机实际验收：完整 CTest 5/5 套件通过（总耗时 67.33 秒）。

| 测试套件 | 实测结果 |
|---|---|
| compiler_liveness_unit | 4 个手算夹具（6 种场景）全部通过 |
| compiler_liveness_integration | 39/39 个真实程序配置通过，汇编和 metrics 文件逐字节一致 |
| compiler_regression | 42/42 项静态回归通过 |
| compiler_benchmark_static | 52/52 个第二阶段基准编译配置通过 |
| compiler_mars | 22/22 次真实 MARS 执行输出回归通过 |

本批不重新运行第二阶段完整 56 次 MARS 性能消融实验；保留其原始报告，不生成新的性能提升数字。远程 GitHub Actions 未执行。

## 4. 后续边界

T01、T02 已完成。此处的分析是后端 LLVM-like IR 的逻辑活跃性，不是已发射物理 MIPS 指令的活跃性，亦不含完整机器指令固定寄存器约束、子指令临时量、调用 clobber 和内存别名分析。下一批 T03/T04 处理可着色值分类、调用/指令约束、干涉图与着色；本批不实现这些内容，也不添加 `--regalloc graph` 或宣称降低 spill。
