# 第一阶段：工程化完善验收记录

## 范围

保留前六个课程版本及 `hw7_code_optimization/Output` 中的原始样例和结果，以第七阶段为主实现。新增统一构建、测试和示例入口，不整体搬迁原有源码，不新增 DCE、图着色等优化算法。

## 已完成

| 内容 | 实现 |
| --- | --- |
| 仓库构建 | 根目录 CMake / GNU Make；源码目录仍可单独构建；生成文件与源码分离 |
| 编译驱动 | 支持位置参数、`-o`、`-O0` / `-O1`、`--dump-dir`、`--error-file` 和帮助 |
| 优化开关 | 移除原先 IR 输出及其他阶段对优化等级、Token 计数的隐式改写，保证 CLI 有效 |
| 文件管理 | 创建输出目录，集中处理文件打开和关闭错误，避免输入/输出重合 |
| 异常输入 | 修复 EOF 的字符类型和扫描问题，处理空程序、未关闭注释/字符串、非法字符及部分不可恢复语法错误 |
| 诊断 | 合法输入生成空诊断文件，非法输入返回非零状态，保留 a–m 课程错误码格式 |
| 测试 | 10 类合法样例分别执行 O0/O1，19 类错误样例，另有优化开关、兼容模式和 CLI 检查 |
| 目标执行 | 提供 MARS 测试入口，预期运行输出定义在 `tests/cases.json` |
| 文档 | 根目录 README、示例和本验收记录；新增 GitHub Actions 工作流与忽略规则 |

## 本地验收结果

Windows，GCC 15.2.0（MinGW-w64），CMake 4.2.0-rc1，Python 3.9.13。

| 操作 | 实际结果 |
| --- | --- |
| CMake 配置与编译 | 通过 |
| `ctest --test-dir build --output-on-failure` | 1/1 CTest 套件通过（内部 42 项检查） |
| `cmake --build build --target run` | 通过，生成 `build/demo/demo.s` |
| `make -j6 all` | 通过 |
| `make test` | 42 项检查通过，0 项失败 |
| 原仓库综合样例，分别使用 O0 / O1 | 均生成汇编，优化开关有效 |
| MARS 实际运行 | 22/22 项通过，0 项失败（10 类合法程序，11 组输入，每组 O0/O1 双编译） |
| GitHub Actions Linux | 工作流已配置，未在本机运行远程 CI |

原有综合样例的静态 IR 统计重新核实：O0 的 Load/Store 为 46/22，O1 为 12/10。两组总数分别为 68 与 22，单样例降幅约 67.6%。这一统计不代表动态执行指令或运行时间减少 67.6%。

使用用户本地 MARS JAR 与实际 JDK 17.0.10 可执行文件完成执行验证。每次分别生成 O0/O1 汇编，MARS 的标准输出与测试预期完全匹配。编译检查与 MARS 执行检查分别统计，不混用为全语言正确率。

## 复现方式

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
python tests/run_tests.py --compiler build/bin/Compiler.exe --compile-only
ctest --test-dir build --output-on-failure
cmake --build build --target run
```

如需真实汇编运行验收，使用实际的 MARS JAR 路径：

```powershell
python tests/run_tests.py --compiler build/bin/Compiler.exe --mars-jar "D:/tools/Mars4_5.jar" --java "C:/Program Files/Java/jdk-17/bin/java.exe" --require-mars
```

按实际路径替换参数，不要求修改系统 PATH。没有配置模拟器时，不可以将静态编译回归通过率视为汇编执行正确率。

## 下一阶段

在保持正确性回归基础上建立优化评测和独立 Pass 对比，统计静态及动态指令数量、访存开销和寄存器溢出情况。已有的编译器内存安全、极端整数、复杂 Phi 及调用约定等边界情况仍需要进一步测试。
