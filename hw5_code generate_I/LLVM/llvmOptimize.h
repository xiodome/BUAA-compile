/**
 * LLVM中端优化模块
 * 
 * 该模块提供LLVM IR的中端优化功能
 * 包括常量折叠、死代码消除、公共子表达式消除等
 */

#ifndef LLVM_OPTIMIZE_H
#define LLVM_OPTIMIZE_H

#include "llvm.h"

// 优化级别定义
#define OPT_LEVEL_0 0  // 无优化
#define OPT_LEVEL_1 1  // 基本优化：常量折叠、死代码消除
#define OPT_LEVEL_2 2  // 标准优化：包含级别1 + CSE、复制传播
#define OPT_LEVEL_3 3  // 激进优化：包含级别2 + 循环优化、内联

// 优化统计信息
typedef struct OptStats {
    int constantsFolded;        // 常量折叠次数
    int deadInstructionsRemoved;// 死指令删除数
    int cseOptimizations;       // CSE优化次数
    int copiesPropagated;       // 复制传播次数
} OptStats;

// 表达式哈希表条目（用于CSE）
typedef struct ExprHashEntry {
    int opCode;
    int operand1_source;
    int operand1_index;
    int operand2_source;
    int operand2_index;
    int result_source;
    int result_index;
    struct ExprHashEntry* next;
} ExprHashEntry;

#define EXPR_HASH_SIZE 256

// 变量状态（用于常量传播和复制传播）
typedef struct VarState {
    int varIdx;
    int isConstant;
    int constantValue;
    int copiedFrom_source;
    int copiedFrom_index;
} VarState;

// 主优化函数
void LLVMOptimize(int optLevel);

// 优化Pass函数声明
void constantFoldingPass(Function* func);
void algebraicSimplificationPass(Function* func);
void deadCodeEliminationPass(Function* func);
void localCSEPass(Function* func);
void copyPropagationPass(Function* func);
void constantPropagationPass(Function* func);

// 辅助函数
int tryConstantFold(int opCode, int val1, int val2);
int isInstructionPure(int opCode);
unsigned int hashExpression(int opCode, int op1_s, int op1_i, int op2_s, int op2_i);
void printOptStats(OptStats* stats);

#endif // LLVM_OPTIMIZE_H
