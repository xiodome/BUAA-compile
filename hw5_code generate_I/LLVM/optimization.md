# LLVM中端优化建议

本文档为BUAA编译器项目提供LLVM中端优化的建议和实现指南。

## 目录
1. [优化概述](#1-优化概述)
2. [常量折叠与传播](#2-常量折叠与传播)
3. [死代码消除](#3-死代码消除)
4. [公共子表达式消除](#4-公共子表达式消除)
5. [循环优化](#5-循环优化)
6. [内存优化](#6-内存优化)
7. [函数优化](#7-函数优化)
8. [实现建议](#8-实现建议)

---

## 1. 优化概述

中端优化是在LLVM IR层面进行的优化，主要包括：
- **局部优化**：在基本块内进行
- **全局优化**：跨基本块但在函数内进行
- **过程间优化**：跨函数进行

### 1.1 优化优先级（推荐实现顺序）
1. 常量折叠（简单，收益大）
2. 死代码消除（简单，收益大）
3. 公共子表达式消除（中等难度）
4. 复制传播（中等难度）
5. 循环不变量外提（较复杂）
6. 函数内联（较复杂）

---

## 2. 常量折叠与传播

### 2.1 常量折叠 (Constant Folding)
在编译期计算常量表达式的值。

**优化前：**
```llvm
%1 = add i32 2, 3
%2 = mul i32 %1, 4
```

**优化后：**
```llvm
%1 = add i32 5, 0    ; 或直接使用常量
%2 = mul i32 20, 1   ; 或直接使用常量
```

**实现建议：**
```c
// 在 llvmGenerate.c 中添加常量折叠函数
int tryConstantFold(int opCode, int val1, int val2) {
    switch (opCode) {
        case LLVM__ADD: return val1 + val2;
        case LLVM__SUB: return val1 - val2;
        case LLVM__MUL: return val1 * val2;
        case LLVM__DIV: return val2 != 0 ? val1 / val2 : 0;
        case LLVM__REM: return val2 != 0 ? val1 % val2 : 0;
        default: return -1; // 无法折叠
    }
}
```

### 2.2 常量传播 (Constant Propagation)
将已知为常量的变量替换为其常量值。

**优化前：**
```llvm
%x = add i32 0, 5
%y = add i32 %x, 3
```

**优化后：**
```llvm
%x = add i32 0, 5
%y = add i32 5, 3    ; %x 被替换为 5
```

---

## 3. 死代码消除

### 3.1 基本死代码消除 (Dead Code Elimination)
删除不会被使用的指令。

**识别条件：**
- 指令的结果从未被使用
- 指令无副作用（非store、call等）

**优化前：**
```llvm
%1 = add i32 2, 3     ; 结果未使用
%2 = mul i32 4, 5     ; 实际使用的结果
ret i32 %2
```

**优化后：**
```llvm
%2 = mul i32 4, 5
ret i32 %2
```

### 3.2 不可达代码消除
删除永远不会执行的代码块。

**实现建议：**
```c
// 在 BasicBlock 结构中添加标记
typedef struct BasicBlock BasicBlock;
struct BasicBlock {
    // ... 现有字段 ...
    int isReachable;    // 是否可达
    int isUsed;         // 结果是否被使用
};

// 遍历检查每条指令是否被使用
void markDeadCode(Function* func) {
    // 1. 标记所有指令为未使用
    // 2. 从返回值/副作用指令反向标记
    // 3. 删除未标记的指令
}
```

---

## 4. 公共子表达式消除

### 4.1 局部公共子表达式消除 (Local CSE)
在单个基本块内消除重复计算。

**优化前：**
```llvm
%1 = add i32 %a, %b
%2 = mul i32 %1, %c
%3 = add i32 %a, %b    ; 与 %1 相同
%4 = mul i32 %3, %d
```

**优化后：**
```llvm
%1 = add i32 %a, %b
%2 = mul i32 %1, %c
; %3 删除
%4 = mul i32 %1, %d    ; 直接使用 %1
```

### 4.2 实现数据结构
```c
// 表达式哈希表
typedef struct ExprHashEntry {
    int opCode;
    int operand1_source;
    int operand1_index;
    int operand2_source;
    int operand2_index;
    int result_source;
    int result_index;
} ExprHashEntry;

// 哈希函数
unsigned int hashExpression(int opCode, int op1_s, int op1_i, int op2_s, int op2_i) {
    return ((opCode * 31 + op1_s) * 31 + op1_i) * 31 + op2_s * 31 + op2_i;
}
```

---

## 5. 循环优化

### 5.1 循环不变量外提 (Loop Invariant Code Motion)
将循环内不变的计算移到循环外。

**优化前：**
```llvm
loop:
  %1 = add i32 %a, %b    ; a, b 在循环内不变
  %2 = mul i32 %i, %1
  ; ...
  br label %loop
```

**优化后：**
```llvm
preheader:
  %1 = add i32 %a, %b    ; 移到循环外
  br label %loop
loop:
  %2 = mul i32 %i, %1
  ; ...
  br label %loop
```

### 5.2 循环展开 (Loop Unrolling)
减少循环控制开销。

**适用条件：**
- 循环次数已知且较小
- 循环体较简单

### 5.3 循环识别
```c
// 识别循环结构（基于 FOR_COND 和 FOR_JR_* 类型）
typedef struct LoopInfo {
    int headerBlockIdx;    // 循环头基本块
    int exitBlockIdx;      // 循环出口基本块
    int* bodyBlockIdxs;    // 循环体基本块
    int bodyBlockCount;
} LoopInfo;
```

---

## 6. 内存优化

### 6.1 mem2reg (Memory to Register)
将局部变量从内存提升到虚拟寄存器。

**优化前：**
```llvm
%x = alloca i32
store i32 5, i32* %x
%1 = load i32, i32* %x
%2 = add i32 %1, 3
```

**优化后：**
```llvm
; alloca 和 store 被消除
%1 = add i32 5, 3
```

### 6.2 实现要点
- 构建支配树
- 计算支配边界
- 插入 φ 函数（SSA形式）
- 变量重命名

### 6.3 简化版实现
对于不涉及控制流合并的简单情况：
```c
// 跟踪每个 alloca 的当前值
typedef struct VarState {
    int allocaIdx;
    int currentValue_source;
    int currentValue_index;
    int hasDefinition;
} VarState;
```

---

## 7. 函数优化

### 7.1 函数内联 (Function Inlining)
将小函数的代码直接插入调用点。

**内联条件：**
- 函数体较小（如少于10条指令）
- 只被调用一次
- 无递归调用

### 7.2 死函数消除
删除从未被调用的函数（已有 `isCalled` 字段支持）。

### 7.3 尾调用优化
将尾递归转换为循环。

---

## 8. 实现建议

### 8.1 优化框架结构
建议创建新文件 `llvmOptimize.c`：

```c
// llvmOptimize.h
#ifndef LLVM_OPTIMIZE_H
#define LLVM_OPTIMIZE_H

// 优化级别
#define OPT_LEVEL_0 0  // 无优化
#define OPT_LEVEL_1 1  // 基本优化
#define OPT_LEVEL_2 2  // 标准优化
#define OPT_LEVEL_3 3  // 激进优化

// 优化函数声明
void LLVMOptimize(int optLevel);
void constantFoldingPass(Function* func);
void deadCodeEliminationPass(Function* func);
void localCSEPass(Function* func);
void copyPropagationPass(Function* func);

#endif
```

### 8.2 优化Pass管理
```c
// 优化pass结构
typedef void (*OptimizationPass)(Function*);

typedef struct OptPassInfo {
    const char* name;
    OptimizationPass pass;
    int minOptLevel;
} OptPassInfo;

// 注册优化passes
OptPassInfo optimizationPasses[] = {
    {"ConstantFolding", constantFoldingPass, 1},
    {"DeadCodeElimination", deadCodeEliminationPass, 1},
    {"LocalCSE", localCSEPass, 2},
    {"CopyPropagation", copyPropagationPass, 2},
};

void LLVMOptimize(int optLevel) {
    for (int i = 0; i < module->functionsSize; i++) {
        if (module->functions[i]->isCalled == 0) continue;
        
        for (int p = 0; p < sizeof(optimizationPasses)/sizeof(OptPassInfo); p++) {
            if (optimizationPasses[p].minOptLevel <= optLevel) {
                optimizationPasses[p].pass(module->functions[i]);
            }
        }
    }
}
```

### 8.3 调试建议
1. 每个优化pass后输出IR便于调试
2. 保持变量编号的一致性
3. 验证优化前后程序语义等价
4. 使用测试用例验证正确性

### 8.4 与现有代码集成
在 `llvm.c` 的 `LLVM()` 函数中添加优化调用：

```c
void LLVM() {
    initialModule();

    LLVMCompUnit(CompUnit);
    LLVMBasicBlock();
    printf("LLVM Part.1 finished!\n");

    LLVMGenerate();
    printf("LLVM Part.2 finished!\n");

    // 添加优化pass
    LLVMOptimize(OPT_LEVEL_2);  // 使用级别2优化
    printf("LLVM Optimization finished!\n");

    fprintfLLVM();
}
```

---

## 参考资源

1. LLVM官方文档: https://llvm.org/docs/
2. Engineering a Compiler (第二版)
3. 编译原理（龙书）第8-9章
4. SSA Book: https://pfalcon.github.io/ssabook/latest/book-full.pdf

---

## 附录：优化检查清单

- [ ] 常量折叠
- [ ] 常量传播
- [ ] 复制传播
- [ ] 死代码消除
- [ ] 不可达代码消除
- [ ] 局部公共子表达式消除
- [ ] 全局公共子表达式消除
- [ ] 循环不变量外提
- [ ] 强度削弱（乘法转移位等）
- [ ] 代数简化（x+0=x, x*1=x等）
- [ ] 函数内联
- [ ] 尾调用优化
