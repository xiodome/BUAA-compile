# 第三阶段第二批：干涉图构建与图着色算法

本批完成 P0 的 T03（干涉图构建）和 T04（图着色分配算法），累计 4/8。范围限定为算法及分配计划的生成和验证；真正的 MIPS 后端接入、溢出加载/保存及调用保护属于第三批 T05/T06，本批不改变默认 LRU 的汇编生成逻辑。

## 1. T03：干涉图构建

新增 `MIPS/interference.c/.h`，按函数建立无向、无自环、边去重的干涉图。输入是第一批的活跃变量分析与同一份后端 LLVM-like IR，保留分析所在的函数内虚拟寄存器编号。实际出现的指令 USE、DEF 或 Phi 边来源组成候选集合；未使用的空余 ID 和 alloca 栈对象不加入图。后端选中的块（含仍可能输出的不可达块）均被覆盖。

### 1.1 建边规则

- 指令 IN 和 OUT 活跃集合中的值建立两两干涉边，包含隐式定义的函数参数。
- 指令 DEF 与 OUT 的值建立干涉边，确保定义不会覆盖仍存活的其他值；多个 DEF 之间建立干涉边。
- 为保证现有多指令 lowering 不会在读取完全部来源前覆盖操作数，保守添加 DEF 与 USE 的干涉边。并不进行寄存器合并或消除此类约束。
- Phi 边将独立的 edge live 集合用于建边；Phi 目标栈槽不被当成前驱边的虚拟寄存器定义。分支之前 IN/OUT 的并集仍然作为保守的同时存活集合。
- 所有 LLVM__CALL（包括库函数）若某值同时属于 IN、OUT 且不是调用定义的结果，标记为 live_across_call。调用结果本身不被误记为跨调用值。

上述规则目标是保守、无冲突的分配计划；某些实际机器指令允许来源和目标复用同一物理寄存器，当前仍约束其不同，因此干涉图可能比最小必要图更密。

### 1.2 数据结构

按虚拟寄存器编号递增建立紧凑顶点下标映射，邻接关系使用 uint64_t 位矩阵存储，支持跨字长的顶点编号、常数时间边查询、边重复检测、无向对称更新及顶点度数统计。N 个候选节点邻接内存为 O(N²/64) 个机器字；仅针对实际候选构建，不使用全局虚拟寄存器预留 ID 数量作为矩阵维度。

## 2. T04：图着色分配算法

新增 `MIPS/graphColor.c/.h`，实现确定性的启发式乐观着色（Optimistic Simplify/Select）：

1. Simplify：在剩余图中优先移除度数小于该顶点允许颜色数的顶点，记录到栈；同类顶点以虚拟 ID 升序决策。
2. Potential Spill：若没有可安全移除节点，选择剩余度数最高的节点（相同度数选 ID 最小者），标为潜在溢出并移入栈，而非立即决定溢出。
3. Select：按栈的逆序恢复节点，从允许的颜色集合去掉已着色邻居使用的颜色，选编号最小的可用颜色。
4. Spill：只有 Select 时合法颜色全部被占用或没有合法颜色，才标记最终待溢出节点。无需溢出的潜在节点仍可成功着色。
5. Verify：检查所有候选的颜色约束、相邻已着色节点颜色不同、简化顺序是顶点排列、溢出统计一致、最终溢出属于潜在溢出。

### 2.1 颜色集合与调用约束

| 类别 | 允许的物理寄存器 |
|---|---|
| 默认候选池（16 色） | $t0–$t7、$s0–$s7 |
| 跨调用存活（8 色） | $s0–$s7 |
| 预留 | 包括 $t8、$t9、$v0、$v1、$a0、$a1–$a3、$k0、$k1、$gp、$sp、$fp、$ra、$zero、$at |

允许在单元测试中传入上述候选池的任意子集（包括空集合），以控制颜色压力。$s 寄存器保护目前只是新后端拟采用的调用约束；旧 LRU 后端尚未消费该分配计划，实际 callee-save 保存恢复需在第三批实现。库函数也保守按调用边界约束，未来应基于实际 lowering 的 clobber 集合做精化。

本批以剩余度数选溢出候选，未实现按使用频率/循环深度的溢出成本（P1）、寄存器合并或迭代 spill rewrite。它是启发式算法，不保证产生全局最少溢出。Simplify/Select 的直接矩阵遍历时间为 O(N²)（物理寄存器数为常量），验证为 O(N²)。分析只在显式启用时执行。

## 3. 输出格式和实测示例

新增编译器参数 `--dump-regalloc`，在原有已配置的 `--dump-dir` 中发出 `regalloc.json`。该参数独立于 `--dump-liveness`，不等同于策略切换；报告顶层 `mode` 固定为 `analysis-only`。

报告按函数包含：

- vertex_count、edge_count、潜在/最终溢出计数、verified；
- nodes：虚拟 ID、度数、是否跨调用、允许的物理寄存器编号、潜在溢出标记、colored/spill 状态、物理寄存器编号和名称；
- edges：无向边的升序 ID 对；
- simplify_order：实际简化顺序（虚拟 ID）。

在已有 `examples/demo.sy` 及 `benchmarks/register_pressure.sy` 上使用 -O1 进行真实编译分析，本次实测：

| 工作负载 / 函数 | 节点 | 干涉边 | 跨调用节点 | 潜在溢出 | 最终待溢出 | 已着色 |
|---|---:|---:|---:|---:|---:|---:|
| demo / sum | 5 | 6 | 1 | 0 | 0 | 5 |
| demo / main | 14 | 17 | 2 | 0 | 0 | 14 |
| register_pressure / main | 54 | 728 | 26 | 18 | 18 | 36 |

sum 函数中虚拟寄存器 0（跨递归调用存活）分到 $s0，其余 1、2、3、4 分到 $t0、$t0、$t1、$t0，复用发生在不相互干涉的值上。

压力用例连续调用 getint，优化后保留的局部结果跨越后续调用；保守规则把这些库调用都当作常规调用，26 个跨调用值在该用例仅允许 8 个 $s 颜色，产生了 18 个最终待溢出的节点。该结果与第二阶段的 LRU 溢出保存/重载 5/5 **不是同口径指标**：待溢出是图中虚拟值的计划，不代表实际发射的 sw/lw 次数。图着色计划尚未参与 MARS 代码执行，不能由此宣称比 LRU 优或劣。下一批应核实库调用 clobber、真实调用保护及溢出 lowering。

## 4. 专项测试与验收证据

- `tests/graph_color_unit.c`：7 个独立手算夹具，涵盖空图和孤立节点、偶数环（潜在溢出但最终无需溢出）、17 节点完全图（16 色必须溢出一个）、跨调用独立颜色限制（9 个互相干涉的跨调用值只有 8 色）、跨 64 位邻接矩阵、语义明确的 call/栈地址 IR 与 Phi 边 IR。包含冲突注入负例与确定性复验。
- `tests/run_graph_color_tests.py`：使用独立 Python set/combinations 重建干涉图，复核候选、每条边、度数、跨调用标记、允许颜色、Simplify/Select 的每一步决策及最终冲突，13 个程序 × 3 个中端配置 = 39 个配置（78 次编译，另 1 次独立 graph dump 验证确定性）。各配置开启/关闭分析的汇编与 metrics.json 逐字节一致。

实测各中端配置下跨全部 13 个程序及其函数的汇总：

| 中端配置 | 图节点 | 干涉边 | 跨调用节点 | 潜在溢出 | 最终待溢出 |
|---|---:|---:|---:|---:|---:|
| none | 200 | 148 | 3 | 0 | 0 |
| mem2reg | 137 | 832 | 33 | 18 | 18 |
| mem2reg+gvn | 132 | 815 | 33 | 18 | 18 |

上述数据为每函数图计数求和，反映此保守候选池及建边规则下的计划复杂度；未用实际硬件计时，不构成性能实验。T03/T04 专项 2/2 套件通过，39/39 配置零着色冲突。

最终完整 CTest 本机执行结果：7/7 测试套件全部通过（74.03 秒）。

| 测试套件 | 实测结果 |
|---|---|
| compiler_graph_color_unit | 7 个算法夹具通过 |
| compiler_graph_color_integration | 39/39 个真实编译配置通过，开启分析前后产物一致 |
| compiler_liveness_unit | 4 个手算夹具（6 种场景）通过 |
| compiler_liveness_integration | 39/39 个配置通过 |
| compiler_regression | 42/42 项静态回归通过 |
| compiler_benchmark_static | 52/52 个第二阶段基准编译配置通过 |
| compiler_mars | 22/22 次原有 LRU 后端的真实 MARS 执行回归通过 |

本批未重新运行第二阶段完整 56 次动态指令评测，原评测报告保留不变。

## 5. 复现

```powershell
cmake --build build
ctest --test-dir build -R compiler_graph_color --output-on-failure
ctest --test-dir build --output-on-failure
```

```powershell
.\build\bin\Compiler.exe examples/demo.sy -O1 --dump-liveness --dump-regalloc -o build/graph-demo/program.s --dump-dir build/graph-demo/ir --error-file build/graph-demo/error.txt
.\build\bin\Compiler.exe benchmarks/register_pressure.sy -O1 --dump-regalloc -o build/graph-pressure/program.s --dump-dir build/graph-pressure/ir --error-file build/graph-pressure/error.txt
```

本次原始示例报告保存在上述本地忽略目录；其他测试输出可查 `build/Testing/Temporary/LastTest.log`。选择干净输出目录，避免误读之前的报告。未实施 T05–T08、P1/P2 内容，未推送 GitHub 或运行远程 CI。
