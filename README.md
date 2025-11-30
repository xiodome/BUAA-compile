# BUAA-compile
BUAA-compile class experiment

## 项目结构

```
├── hw1_grammar_interpretation    # 文法解释
├── hw2_lexical_analysis         # 词法分析
├── hw3_syntax_analysis          # 语法分析
├── hw4_semantic_analysis        # 语义分析
└── hw5_code generate_I          # LLVM IR代码生成
    ├── LLVM/                    # LLVM IR相关模块
    │   ├── llvm.c               # LLVM主模块
    │   ├── llvmGenerate.c       # IR生成
    │   ├── llvmOptimize.c       # 中端优化模块
    │   ├── llvmOptimize.h       # 优化头文件
    │   └── optimization.md      # 优化文档
    └── ...
```

## LLVM中端优化

项目包含一个可扩展的中端优化框架，详见 [优化文档](hw5_code%20generate_I/LLVM/optimization.md)。

### 已实现的优化Pass

- 常量折叠 (Constant Folding)
- 代数简化 (Algebraic Simplification)
- 死代码消除 (Dead Code Elimination)
- 公共子表达式消除 (Common Subexpression Elimination)
- 复制传播 (Copy Propagation)
- 常量传播 (Constant Propagation)

### 启用优化

在 `llvm.c` 中取消注释以启用优化：

```c
void LLVM() {
    // ...
    LLVMOptimize(OPT_LEVEL_2);  // 启用级别2优化
    // ...
}
```

## 构建

```bash
cd "hw5_code generate_I"
mkdir build && cd build
cmake ..
make
```
