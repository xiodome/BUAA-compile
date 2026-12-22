# BUAA SysY 优化型编译器

一个使用 C11 自行实现的 SysY 编译器，支持从源程序到 LLVM IR，再到 MIPS 汇编的完整编译流程。项目源于北航编译原理课程实验，保留七个阶段的历史代码；目前以 **hw7_code_optimization** 为功能完整的主实现。

## 特性

- **前端**：词法分析、递归下降语法分析、树形语法结构、分层符号表及课程规定的 a–m 错误码检查。
- **IR 生成**：自定义 Module / Function / BasicBlock / Instruction 结构，支持整数、数组、静态变量、函数和递归、分支、循环及短路求值。
- **中端**：基本块划分、控制流图（CFG）、可达性与支配关系分析、基于支配边界的 Phi 插入、Mem2Reg、GVN、常量折叠、代数化简和 Phi 消除。
- **后端**：MIPS 指令转换，支持 LRU（默认）和基于活跃变量分析、干涉图及图着色的物理寄存器分配，包含栈空间管理、溢出重载、调用保护及部分冗余跳转消除。
- **工程化**：CMake / GNU Make 构建入口、命令行参数、分离的输出文件、错误退出码、Python 回归测试，以及可选的 MARS 执行检查。

本项目生成 LLVM 风格 IR 文本及 MIPS 汇编，不依赖 LLVM 官方库；并非完整的 C 语言或标准 MIPS ABI 实现。

## 编译流程

```mermaid
flowchart TD
    A[SysY source] --> B[Lexer]
    B --> C[Recursive-descent parser]
    C --> D[Semantic analysis and symbol table]
    D --> E[LLVM IR generation]
    E --> F[Basic-block preparation]
    F --> G{O1 enabled?}
    G -->|Yes| H[CFG, dominators and dominance frontier]
    H --> I[Mem2Reg and SSA]
    I --> J[GVN and Phi elimination]
    G -->|No| K{Register allocator}
    J --> K
    K -->|lru| L[LRU register allocation]
    K -->|graph| N[Liveness, interference graph and coloring]
    L --> M[MIPS assembly]
    N --> P[Stack frame, spill and call lowering]
    P --> M
```

## 快速开始

依赖：GCC（C11，包括源码中使用的 GNU 扩展）、CMake 3.17+、GNU Make；自动化测试另外需要 Python 3.8+。无需安装 LLVM SDK。MIPS 执行测试可选，需要 JDK（Java 和 javac）及用户本地的 MARS 4.5 JAR。

### Windows（PowerShell + MinGW-w64）

在仓库根目录运行：

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
cmake --build build --target run
```

编译器为 `build/bin/Compiler.exe`，示例汇编为 `build/demo/demo.s`。

### Linux（GCC）

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure
cmake --build build --target run
```

编译器为 `build/bin/Compiler`。已配置 GitHub Actions 在 Linux 上运行同一套回归测试；该远程工作流尚未实际触发。本地 Windows 验证状态见 [阶段验收](docs/phase1-acceptance.md)。

也可以使用 GNU Make（仍需 CMake 提供跨平台文件操作）：

```bash
make -j4
make test
make run
make clean
```

Make 的构建结果位于 `hw7_code_optimization/build-make/`，不会覆盖 CMake 的 `build/`。

## 命令行使用

```powershell
.\build\bin\Compiler.exe examples/demo.sy -O0 -o build/demo-O0/program.s --dump-dir build/demo-O0/ir --error-file build/demo-O0/error.txt
.\build\bin\Compiler.exe examples/demo.sy -O1 -o build/demo-O1/program.s --dump-dir build/demo-O1/ir --error-file build/demo-O1/error.txt
.\build\bin\Compiler.exe --help
```

Linux 将可执行文件路径替换为 `./build/bin/Compiler` 即可。

| 参数 | 说明 |
| --- | --- |
| `input.sy` | SysY 源文件；省略时使用当前工作目录下的 `testfile.txt` |
| `-O0` | 仅执行基本块准备，不启用 Mem2Reg、GVN；后端固有的精简逻辑仍保留 |
| `-O1` | 执行 CFG、Mem2Reg、GVN 和 Phi 消除（默认） |
| `--passes MODE` | `none`、`mem2reg`、`mem2reg+gvn`，与 `-O0`/`-O1` 按最后出现的设置生效 |
| `--backend-cleanup on\|off` | 控制原有函数调用冗余保存/恢复与顺序跳转精简；默认开启 |
| `--regalloc MODE` | `lru`（默认）或 `graph`；独立于中端 Pass 选择，重复指定时最后一个生效 |
| `--dump-liveness` | 导出后端 IR 的基本块级、指令级活跃变量及 Phi 边信息；不改变寄存器分配 |
| `--dump-regalloc` | 导出干涉图与图着色分配计划；仅分析，不切换实际寄存器分配策略 |
| `-o FILE` | MIPS 汇编目标，默认为当前目录的 `mips.txt` |
| `--dump-dir DIR` | 调试/中间文件目录，默认 `Output/` |
| `--error-file FILE` | a–m 课程诊断文件，默认 `error.txt` |
| `-h` / `--help` | 显示帮助 |

支持带空格的路径（需要加引号），父目录不存在时自动创建。保留原课程的 **无参数模式**：在含有 `testfile.txt` 的目录执行编译器即可。失败不会生成或更新目标汇编；如果同名文件来自先前运行，则不会自动删除。建议为不同优化等级使用不同输出目录，避免把旧的 CFG 或汇编当作本次结果。

### 退出码

| 退出码 | 含义 |
| --- | --- |
| 0 | 编译成功 |
| 1 | 源程序错误（或编译器内部异常路径） |
| 2 | 参数错误或输入输出路径冲突 |
| 3 | 文件访问、目录创建或输出写入错误 |
| 4 | 后端分析或图着色代码生成内部错误（例如无效 IR、图着色校验失败） |

规定的 a–m 错误以“行号 错误码”格式写入诊断文件；无法恢复的其他词法/语法错误通过标准错误输出报告。成功编译时诊断文件为空。

### 调试产物

| 文件 | 内容 |
| --- | --- |
| lexer.txt | Token 序列 |
| parser.txt | 语法分析输出 |
| symbol.txt | 符号表 |
| llvm_ir.txt | 初始 LLVM IR |
| mid_end.txt | 基本块整理后的 IR |
| CFG.txt | 控制流图、支配及变量分析信息（O1） |
| mem2reg.txt | Mem2Reg、GVN、Phi 降低相关调试 IR（O1，不保证可直接由官方 LLVM 工具执行） |
| metrics.json | 本次编译的 Pass 配置、IR 计数、实际寄存器分配策略、溢出/调用保护/Phi 计数及后端精简计数 |
| liveness.json | 启用 `--dump-liveness` 时生成；各函数 CFG、基本块/指令 USE、DEF、IN、OUT 及 Phi 边活跃信息 |
| regalloc.json | 启用 `--dump-regalloc` 时生成；干涉图节点和边、允许的颜色、简化顺序、着色计划及待溢出节点 |

## 自动化测试

```powershell
python tests/run_tests.py --compiler build/bin/Compiler.exe --compile-only
```

测试在独立临时目录运行，不覆盖仓库中的历史输出。覆盖 O0/O1 两种编译模式、合法程序、13 类课程错误码、异常输入、命令行和输出目录。编译测试检查退出码、诊断和生成的汇编/IR 结构，而不是判断汇编运行结果。

如已安装 MARS，可使用相同的用例进行真实执行校验，包含输入数据及预期标准输出：

```powershell
python tests/run_tests.py --compiler build/bin/Compiler.exe --mars-jar "D:/tools/Mars4_5.jar" --require-mars
```

若系统 PATH 中的 `java` 启动失败，可追加 `--java "C:/Program Files/Java/jdk-17/bin/java.exe"`，或在当前终端设置 `MARS_JAVA` 环境变量指向实际 Java 可执行文件（按本机安装路径修改），无需修改系统 PATH。

或在 CMake 配置时指定自己的实际 JAR 路径：

```powershell
cmake -S . -B build -DMARS_JAR="D:/tools/Mars4_5.jar"
ctest --test-dir build --output-on-failure
```

必要时配置时同时传入 `-DMARS_JAVA="C:/Program Files/Java/jdk-17/bin/java.exe"`，让 CTest 使用指定的 Java。

未配置模拟器时，MARS 执行检查会明确显示 SKIPPED。配置 `--require-mars` 后缺少 Java 或 JAR 将使测试失败，不会被静默跳过。

MARS 执行时使用测试工具编译的内存首选项适配器，隔离 Windows 注册表和个人 GUI 设置；不修改系统配置。若 `javac` 不在 Java 同一目录或 PATH 中，可用 `--javac`（或 `MARS_JAVAC`）明确指定编译器。

## 编译优化评测（第二阶段）

评测采用相同程序和输入比较四个顺序消融组，验证预期输出后读取 MARS `ic` 动态指令计数。

| 配置 | CFG/Mem2Reg | GVN | 后端精简 |
| --- | --- | --- | --- |
| baseline | 关闭 | 关闭 | 关闭 |
| mem2reg | 开启 | 关闭 | 关闭 |
| gvn | 开启 | 开启 | 关闭 |
| full | 开启 | 开启 | 开启 |

在已配置 MARS 的本地 CMake 构建目录运行：

```powershell
cmake --build build --target benchmark
```

仅静态统计（不运行汇编）：

```powershell
cmake --build build --target benchmark-static
```

也可独立运行脚本（请替换 Java 和 JAR 路径）：

```powershell
python benchmarks/run_benchmarks.py --compiler build/bin/Compiler.exe --mars-jar "D:/tools/Mars4_5.jar" --java "C:/Program Files/Java/jdk-17/bin/java.exe" --repeats 3 --jobs 4
```

每次评测生成独立目录 `build/benchmarks/<timestamp>/`，包含 `compile.csv`、`execution.csv`、`summary.json`、`report.md`，以及可核查的编译和模拟器日志。指标口径、失败处理与已验证结果见 [第二阶段验收](docs/phase2-acceptance.md) 和 [评测指南](benchmarks/README.md)。

## 活跃变量分析（第三阶段第一批）

分析器在 MIPS 指令生成前，读取后端实际选中的、已完成 Phi 降低的 LLVM-like IR。它按函数构建控制流边，反向迭代求解基本块活跃集合，再逐指令计算活跃集合。Phi 边上的来源值单独记录，栈分配对象也单独标识。分析默认关闭，以保持已有编译与性能评测行为不变。

```powershell
.\build\bin\Compiler.exe examples/demo.sy -O1 --dump-liveness -o build/liveness-demo/program.s --dump-dir build/liveness-demo/ir --error-file build/liveness-demo/error.txt
Get-Content build/liveness-demo/ir/liveness.json
ctest --test-dir build -R compiler_liveness --output-on-failure
```

报告中每个整数代表该函数的虚拟寄存器编号，`stack_slots` 表示 alloca 定义的局部存储地址（不是普通图着色候选）。使用新的输出目录避免读取上次运行遗留的分析文件。算法解释、已有 LRU 机制分析和专项测试见 [第三阶段第一批](docs/phase3-batch1-acceptance.md)。

## 干涉图与图着色（第三阶段第二批）

复用活跃变量分析按函数构造无向干涉图，排除 alloca 栈对象，保守处理跨调用存活与多指令 lowering 的操作数约束。基于启发式乐观 Simplify/Select 算法生成可验证的物理寄存器分配计划：候选为 $t0–$t7、$s0–$s7，跨调用值只允许 $s0–$s7 或计划溢出。

```powershell
.\build\bin\Compiler.exe examples/demo.sy -O1 --dump-liveness --dump-regalloc -o build/graph-demo/program.s --dump-dir build/graph-demo/ir --error-file build/graph-demo/error.txt
Get-Content build/graph-demo/ir/regalloc.json
ctest --test-dir build -R compiler_graph_color --output-on-failure
```

`--dump-regalloc` 可单独使用，只负责输出分析计划，不改变选择的分配策略。详细算法、测试结果与压力用例分析见 [第三阶段第二批](docs/phase3-batch2-acceptance.md)。

## 图着色后端接入（第三阶段第三批）

使用 `--regalloc graph` 启用新的 MIPS 代码生成路径；不指定参数或使用 `--regalloc lru` 则保留原 LRU。两种策略与 `-O0`、`-O1`、`--passes` 独立组合，重复指定策略时最后一个生效。

```powershell
.\build\bin\Compiler.exe examples/demo.sy -O1 --regalloc graph --dump-regalloc -o build/graph-demo/program.s --dump-dir build/graph-demo/ir --error-file build/graph-demo/error.txt
Get-Content build/graph-demo/ir/metrics.json
ctest --test-dir build -R compiler_regalloc --output-on-failure
```

图着色后端将计划落实为实际物理寄存器映射、固定栈帧中的溢出槽、Phi 边传输槽以及被调用者保存寄存器的保存与恢复。`metrics.json` 记录实际选择的策略、着色和溢出值数、实际溢出保存/重载指令数及调用保护与 Phi 指令数。图计划中的溢出值数与汇编中的溢出指令数不是同一指标；当前仍保守约束库函数调用，不能直接断言图着色优于 LRU。详见 [第三阶段第三批](docs/phase3-batch3-acceptance.md)。

## 寄存器分配策略对照实验（第三阶段第四批）

使用相同源程序、输入、中端 Pass 和后端 cleanup 设置配对评测 LRU 与 Graph。覆盖 15 个工作负载、17 组输入以及三种中端 Pass 配置，每次编译配置重复 3 次。本地实际通过 90/90 个编译配置（270 次编译）及 102/102 次 MARS 执行；中端 IR 哈希一致，所有运行输出均与预期匹配，最终完整 CTest 11/11 套通过。

| 中端 Pass | LRU 动态指令 | Graph 动态指令 | 下降比例 |
| --- | ---: | ---: | ---: |
| none | 3339 | 3060 | 8.36% |
| mem2reg | 2919 | 2683 | 8.08% |
| mem2reg+gvn（O1） | 2865 | 2630 | 8.20% |

O1 下，频繁函数调用用例动态指令下降 22.31%，但高寄存器压力用例增加 21.71%，总静态汇编指令数也略有增加。此实验衡量的是完整后端策略而非独立着色算法，MARS 动态指令数不等于真实运行耗时；默认仍保持 LRU。

```powershell
cmake --build build --target benchmark-regalloc        # 已配置 MARS_JAR
cmake --build build --target benchmark-regalloc-static # 仅静态检查
ctest --test-dir build -R compiler_regalloc_benchmark --output-on-failure
```

原始运行存放在 `build/regalloc-benchmarks/` 下，结果快照见 [`benchmarks/results/phase3/`](benchmarks/results/phase3/)，完整方法、实际数据、收益和不足见 [第三阶段第四批验收](docs/phase3-batch4-acceptance.md)。第三阶段 P0 的 T01–T08 均已实现。

## 仓库结构

```text
.
├── CMakeLists.txt           # 根目录 CMake 构建入口
├── Makefile                 # 根目录 GNU Make 构建入口
├── examples/                # 可直接编译的示例
├── tests/                   # 测试数据与自动化测试工具
├── benchmarks/              # 优化消融、指标统计及评测结果
├── docs/                    # 工程化验收说明
├── hw1_grammar_interpretation/
├── hw2_lexical_analysis/
├── hw3_syntax_analysis/
├── hw4_semantic_analysis/
├── hw5_code generate_I/
├── hw6_code_generate_II/
└── hw7_code_optimization/   # 当前主实现
    ├── compiler.c           # 编译驱动与参数解析
    ├── driver.c/.h          # 路径与输出文件管理
    ├── Lexer/
    ├── Parser/
    ├── Element/
    ├── Symbol/
    ├── Error/
    ├── LLVM/
    ├── Mid-end/
    ├── MIPS/
    └── Output/              # 原课程历史样例与输出（保留）
```

## 当前限制及后续方向

- 编译回归通过不代表生成的汇编在所有场景正确运行；必须借助 MARS 或其他兼容模拟器进行执行验证。
- 已完成四组顺序消融和基准测试；动态执行指令数不等同于实际运行耗时，静态 LW/SW 数也不等同于动态访存次数。
- 默认继续使用 LRU；图着色已接入实际 MIPS 代码生成，使用显式参数切换。保守的跨调用约束、溢出启发式及基于栈槽的 Phi 降低仍有精化空间。
- 当前仍含全局状态、固定容量数据结构及较多手工内存管理逻辑；一般错误处理已经改进，但不承诺对任意畸形、大规模或深度嵌套程序的完全健壮性。
- 已完成两种分配策略的受控对比实验；后续可优先精化库函数实际 clobber 约束、溢出代价和 Phi 降低，再考虑 DCE 等进一步优化。
