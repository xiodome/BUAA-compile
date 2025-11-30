/**
 * LLVM中端优化模块实现
 * 
 * 该文件实现LLVM IR的中端优化功能
 */

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "../global.h"
#include "llvmOptimize.h"

// 常量定义
#define VAR_BUFFER_SIZE 100  // 局部变量缓冲区大小

// 全局优化统计
static OptStats globalStats = {0};

// 表达式哈希表（用于CSE）
static ExprHashEntry* exprHashTable[EXPR_HASH_SIZE];

/**
 * 主优化函数
 * @param optLevel 优化级别 (0-3)
 */
void LLVMOptimize(int optLevel) {
    if (optLevel == OPT_LEVEL_0) {
        printf("Optimization disabled.\n");
        return;
    }

    memset(&globalStats, 0, sizeof(OptStats));

    for (int i = 0; i < module->functionsSize; i++) {
        Function* func = module->functions[i];
        if (func->isCalled == 0) continue;

        // 级别1优化：基本优化
        if (optLevel >= OPT_LEVEL_1) {
            constantFoldingPass(func);
            algebraicSimplificationPass(func);
            deadCodeEliminationPass(func);
        }

        // 级别2优化：标准优化
        if (optLevel >= OPT_LEVEL_2) {
            constantPropagationPass(func);
            copyPropagationPass(func);
            localCSEPass(func);
            // 再次运行死代码消除
            deadCodeEliminationPass(func);
        }

        // 级别3优化：激进优化
        if (optLevel >= OPT_LEVEL_3) {
            // TODO: 循环优化、函数内联等
        }
    }

    printOptStats(&globalStats);
}

/**
 * 尝试常量折叠
 * @param opCode 操作码
 * @param val1 第一个操作数
 * @param val2 第二个操作数
 * @param success 输出参数：折叠是否成功（用于除零检测）
 * @return 折叠后的常量值
 */
int tryConstantFoldWithCheck(int opCode, int val1, int val2, int* success) {
    *success = 1;
    switch (opCode) {
        case LLVM__ADD: return val1 + val2;
        case LLVM__SUB: return val1 - val2;
        case LLVM__MUL: return val1 * val2;
        case LLVM__DIV: 
            if (val2 == 0) {
                *success = 0;  // 除零，不进行折叠
                return 0;
            }
            return val1 / val2;
        case LLVM__REM: 
            if (val2 == 0) {
                *success = 0;  // 除零，不进行折叠
                return 0;
            }
            return val1 % val2;
        default: 
            *success = 0;
            return 0;
    }
}

/**
 * 尝试常量折叠（简化版本，用于已知安全的操作）
 */
int tryConstantFold(int opCode, int val1, int val2) {
    int success;
    return tryConstantFoldWithCheck(opCode, val1, val2, &success);
}

/**
 * 常量折叠Pass
 * 在编译期计算常量表达式
 */
void constantFoldingPass(Function* func) {
    for (int b = 0; b < func->basicBlocksSize; b++) {
        BasicBlock* block = func->basicBlocks[b];
        
        for (int i = 0; i < block->instructionsSize; i++) {
            Instruction* ins = block->instructions[i];
            
            // 只处理二元运算指令
            if (ins->opCode < LLVM__ADD || ins->opCode > LLVM__REM) continue;
            if (ins->opCode == LLVM__ICMP) continue;
            
            // 检查两个操作数是否都是常量
            if (ins->value_Source[1] == SOURCE_CONSTNUM && 
                ins->value_Source[2] == SOURCE_CONSTNUM) {
                
                int val1 = ins->value_Index[1];
                int val2 = ins->value_Index[2];
                int success;
                int result = tryConstantFoldWithCheck(ins->opCode, val1, val2, &success);
                
                // 如果折叠失败（如除零），跳过此指令
                if (!success) continue;
                
                // 将指令转换为常量赋值 (add 0, result)
                ins->opCode = LLVM__ADD;
                ins->value_Source[1] = SOURCE_CONSTNUM;
                ins->value_Index[1] = 0;
                ins->value_Source[2] = SOURCE_CONSTNUM;
                ins->value_Index[2] = result;
                
                globalStats.constantsFolded++;
            }
        }
    }
}

/**
 * 代数简化Pass
 * 简化常见的代数恒等式：x+0=x, x*1=x, x*0=0 等
 */
void algebraicSimplificationPass(Function* func) {
    for (int b = 0; b < func->basicBlocksSize; b++) {
        BasicBlock* block = func->basicBlocks[b];
        
        for (int i = 0; i < block->instructionsSize; i++) {
            Instruction* ins = block->instructions[i];
            
            // x + 0 = x 或 0 + x = x
            if (ins->opCode == LLVM__ADD) {
                if (ins->value_Source[1] == SOURCE_CONSTNUM && ins->value_Index[1] == 0) {
                    // 结果等于第二个操作数
                    ins->value_Source[1] = ins->value_Source[2];
                    ins->value_Index[1] = ins->value_Index[2];
                    ins->value_Source[2] = SOURCE_CONSTNUM;
                    ins->value_Index[2] = 0;
                }
                else if (ins->value_Source[2] == SOURCE_CONSTNUM && ins->value_Index[2] == 0) {
                    // 已经是 x + 0 形式，可以简化
                }
            }
            
            // x - 0 = x
            if (ins->opCode == LLVM__SUB) {
                if (ins->value_Source[2] == SOURCE_CONSTNUM && ins->value_Index[2] == 0) {
                    // 转换为 add x, 0
                    ins->opCode = LLVM__ADD;
                }
            }
            
            // x * 1 = x
            if (ins->opCode == LLVM__MUL) {
                if (ins->value_Source[1] == SOURCE_CONSTNUM && ins->value_Index[1] == 1) {
                    ins->opCode = LLVM__ADD;
                    ins->value_Source[1] = ins->value_Source[2];
                    ins->value_Index[1] = ins->value_Index[2];
                    ins->value_Source[2] = SOURCE_CONSTNUM;
                    ins->value_Index[2] = 0;
                }
                else if (ins->value_Source[2] == SOURCE_CONSTNUM && ins->value_Index[2] == 1) {
                    ins->opCode = LLVM__ADD;
                    ins->value_Source[2] = SOURCE_CONSTNUM;
                    ins->value_Index[2] = 0;
                }
                // x * 0 = 0
                else if ((ins->value_Source[1] == SOURCE_CONSTNUM && ins->value_Index[1] == 0) ||
                         (ins->value_Source[2] == SOURCE_CONSTNUM && ins->value_Index[2] == 0)) {
                    ins->opCode = LLVM__ADD;
                    ins->value_Source[1] = SOURCE_CONSTNUM;
                    ins->value_Index[1] = 0;
                    ins->value_Source[2] = SOURCE_CONSTNUM;
                    ins->value_Index[2] = 0;
                }
                // x * 2 = x + x (强度削弱示例)
                else if (ins->value_Source[2] == SOURCE_CONSTNUM && ins->value_Index[2] == 2) {
                    ins->opCode = LLVM__ADD;
                    ins->value_Source[2] = ins->value_Source[1];
                    ins->value_Index[2] = ins->value_Index[1];
                }
            }
            
            // x / 1 = x
            if (ins->opCode == LLVM__DIV) {
                if (ins->value_Source[2] == SOURCE_CONSTNUM && ins->value_Index[2] == 1) {
                    ins->opCode = LLVM__ADD;
                    ins->value_Source[2] = SOURCE_CONSTNUM;
                    ins->value_Index[2] = 0;
                }
            }
        }
    }
}

/**
 * 判断指令是否为纯函数（无副作用）
 */
int isInstructionPure(int opCode) {
    switch (opCode) {
        case LLVM__ADD:
        case LLVM__SUB:
        case LLVM__MUL:
        case LLVM__DIV:
        case LLVM__REM:
        case LLVM__ICMP:
        case LLVM__OR:
        case LLVM__AND:
        case LLVM__LOAD:
        case LLVM__ALLOCA:
        case LLVM__GETELEMENTPTR:
        case LLVM__ZEXT:
            return 1;
        default:
            return 0;
    }
}

/**
 * 死代码消除Pass
 * 删除结果未被使用的纯指令
 */
void deadCodeEliminationPass(Function* func) {
    // 简化版本：标记每个局部变量是否被使用
    int* usedVars = calloc(func->functionAramIdx + VAR_BUFFER_SIZE, sizeof(int));
    
    // 第一遍：标记所有被使用的变量
    for (int b = 0; b < func->basicBlocksSize; b++) {
        BasicBlock* block = func->basicBlocks[b];
        
        for (int i = 0; i < block->instructionsSize; i++) {
            Instruction* ins = block->instructions[i];
            
            // 标记操作数中的局部变量为已使用
            for (int v = 1; v < ins->valuesSize; v++) {
                if (ins->value_Source[v] == SOURCE_LOCAL && ins->value_Index[v] >= 0) {
                    usedVars[ins->value_Index[v]] = 1;
                }
            }
            
            // 对于某些指令，第一个操作数也是被使用的（如store, br等）
            if (ins->opCode == LLVM__STORE || ins->opCode == LLVM__BR || ins->opCode == LLVM__RET) {
                if (ins->value_Source[0] == SOURCE_LOCAL && ins->value_Index[0] >= 0) {
                    usedVars[ins->value_Index[0]] = 1;
                }
            }
        }
    }
    
    // 第二遍：删除未使用的纯指令
    for (int b = 0; b < func->basicBlocksSize; b++) {
        BasicBlock* block = func->basicBlocks[b];
        int writeIdx = 0;
        
        for (int i = 0; i < block->instructionsSize; i++) {
            Instruction* ins = block->instructions[i];
            int keep = 1;
            
            // 检查是否可以删除
            if (isInstructionPure(ins->opCode) && ins->valuesSize > 0) {
                if (ins->value_Source[0] == SOURCE_LOCAL && ins->value_Index[0] >= 0) {
                    if (!usedVars[ins->value_Index[0]]) {
                        keep = 0;
                        globalStats.deadInstructionsRemoved++;
                    }
                }
            }
            
            if (keep) {
                block->instructions[writeIdx++] = ins;
            } else {
                // Note: Instruction struct uses fixed-size arrays only, no dynamic fields
                // to free. A single free() is sufficient for cleanup.
                free(ins);
            }
        }
        block->instructionsSize = writeIdx;
    }
    
    free(usedVars);
}

/**
 * 计算表达式哈希值
 */
unsigned int hashExpression(int opCode, int op1_s, int op1_i, int op2_s, int op2_i) {
    unsigned int hash = opCode;
    hash = hash * 31 + op1_s;
    hash = hash * 31 + op1_i;
    hash = hash * 31 + op2_s;
    hash = hash * 31 + op2_i;
    return hash % EXPR_HASH_SIZE;
}

/**
 * 清空表达式哈希表
 */
static void clearExprHashTable() {
    for (int i = 0; i < EXPR_HASH_SIZE; i++) {
        ExprHashEntry* entry = exprHashTable[i];
        while (entry) {
            ExprHashEntry* next = entry->next;
            free(entry);
            entry = next;
        }
        exprHashTable[i] = NULL;
    }
}

/**
 * 在哈希表中查找表达式
 */
static ExprHashEntry* findExpression(int opCode, int op1_s, int op1_i, int op2_s, int op2_i) {
    unsigned int hash = hashExpression(opCode, op1_s, op1_i, op2_s, op2_i);
    ExprHashEntry* entry = exprHashTable[hash];
    
    while (entry) {
        if (entry->opCode == opCode &&
            entry->operand1_source == op1_s && entry->operand1_index == op1_i &&
            entry->operand2_source == op2_s && entry->operand2_index == op2_i) {
            return entry;
        }
        entry = entry->next;
    }
    return NULL;
}

/**
 * 将表达式添加到哈希表
 */
static void addExpression(int opCode, int op1_s, int op1_i, int op2_s, int op2_i, int res_s, int res_i) {
    unsigned int hash = hashExpression(opCode, op1_s, op1_i, op2_s, op2_i);
    
    ExprHashEntry* entry = malloc(sizeof(ExprHashEntry));
    entry->opCode = opCode;
    entry->operand1_source = op1_s;
    entry->operand1_index = op1_i;
    entry->operand2_source = op2_s;
    entry->operand2_index = op2_i;
    entry->result_source = res_s;
    entry->result_index = res_i;
    entry->next = exprHashTable[hash];
    exprHashTable[hash] = entry;
}

/**
 * 局部公共子表达式消除Pass
 * 在基本块内消除重复计算
 */
void localCSEPass(Function* func) {
    for (int b = 0; b < func->basicBlocksSize; b++) {
        BasicBlock* block = func->basicBlocks[b];
        clearExprHashTable();
        
        for (int i = 0; i < block->instructionsSize; i++) {
            Instruction* ins = block->instructions[i];
            
            // 只处理二元运算
            if (ins->opCode < LLVM__ADD || ins->opCode > LLVM__AND) continue;
            if (ins->valuesSize < 3) continue;
            
            int op1_s = ins->value_Source[1];
            int op1_i = ins->value_Index[1];
            int op2_s = ins->value_Source[2];
            int op2_i = ins->value_Index[2];
            
            // 查找是否已经计算过
            ExprHashEntry* found = findExpression(ins->opCode, op1_s, op1_i, op2_s, op2_i);
            
            // 对于交换律操作，也检查交换后的版本
            if (!found && (ins->opCode == LLVM__ADD || ins->opCode == LLVM__MUL ||
                          ins->opCode == LLVM__OR || ins->opCode == LLVM__AND)) {
                found = findExpression(ins->opCode, op2_s, op2_i, op1_s, op1_i);
            }
            
            if (found) {
                // 用之前计算的结果替换
                ins->opCode = LLVM__ADD;
                ins->value_Source[1] = found->result_source;
                ins->value_Index[1] = found->result_index;
                ins->value_Source[2] = SOURCE_CONSTNUM;
                ins->value_Index[2] = 0;
                globalStats.cseOptimizations++;
            } else {
                // 添加到哈希表
                addExpression(ins->opCode, op1_s, op1_i, op2_s, op2_i,
                            ins->value_Source[0], ins->value_Index[0]);
            }
        }
    }
    clearExprHashTable();
}

/**
 * 复制传播Pass
 * 将 y = x 形式的赋值中，后续对y的使用替换为x
 */
void copyPropagationPass(Function* func) {
    // 简化版本：仅处理单个基本块内的复制传播
    int maxVars = func->functionAramIdx + VAR_BUFFER_SIZE;
    int* copySource = malloc(maxVars * sizeof(int));
    int* copyIndex = malloc(maxVars * sizeof(int));
    
    for (int b = 0; b < func->basicBlocksSize; b++) {
        BasicBlock* block = func->basicBlocks[b];
        
        // 初始化：每个变量映射到自身
        for (int v = 0; v < maxVars; v++) {
            copySource[v] = SOURCE_LOCAL;
            copyIndex[v] = v;
        }
        
        for (int i = 0; i < block->instructionsSize; i++) {
            Instruction* ins = block->instructions[i];
            
            // 替换操作数中的复制
            for (int v = 1; v < ins->valuesSize; v++) {
                if (ins->value_Source[v] == SOURCE_LOCAL && ins->value_Index[v] >= 0 &&
                    ins->value_Index[v] < maxVars) {
                    int idx = ins->value_Index[v];
                    if (copySource[idx] != SOURCE_LOCAL || copyIndex[idx] != idx) {
                        ins->value_Source[v] = copySource[idx];
                        ins->value_Index[v] = copyIndex[idx];
                        globalStats.copiesPropagated++;
                    }
                }
            }
            
            // 检测复制指令：add %y, %x, 0 或 load
            if (ins->opCode == LLVM__ADD && ins->valuesSize >= 3 &&
                ins->value_Source[2] == SOURCE_CONSTNUM && ins->value_Index[2] == 0 &&
                ins->value_Source[0] == SOURCE_LOCAL && ins->value_Index[0] >= 0) {
                
                int destIdx = ins->value_Index[0];
                if (destIdx < maxVars) {
                    copySource[destIdx] = ins->value_Source[1];
                    copyIndex[destIdx] = ins->value_Index[1];
                }
            }
        }
    }
    
    free(copySource);
    free(copyIndex);
}

/**
 * 常量传播Pass
 * 将已知为常量的变量替换为常量值
 */
void constantPropagationPass(Function* func) {
    int maxVars = func->functionAramIdx + VAR_BUFFER_SIZE;
    int* isConstant = calloc(maxVars, sizeof(int));
    int* constValue = calloc(maxVars, sizeof(int));
    
    for (int b = 0; b < func->basicBlocksSize; b++) {
        BasicBlock* block = func->basicBlocks[b];
        
        for (int i = 0; i < block->instructionsSize; i++) {
            Instruction* ins = block->instructions[i];
            
            // 替换已知常量
            for (int v = 1; v < ins->valuesSize; v++) {
                if (ins->value_Source[v] == SOURCE_LOCAL && ins->value_Index[v] >= 0 &&
                    ins->value_Index[v] < maxVars && isConstant[ins->value_Index[v]]) {
                    ins->value_Source[v] = SOURCE_CONSTNUM;
                    ins->value_Index[v] = constValue[ins->value_Index[v]];
                }
            }
            
            // 检测常量定义：add %x, 0, const 或类似形式
            if (ins->opCode == LLVM__ADD && ins->valuesSize >= 3 &&
                ins->value_Source[0] == SOURCE_LOCAL && ins->value_Index[0] >= 0 &&
                ins->value_Source[1] == SOURCE_CONSTNUM && ins->value_Index[1] == 0 &&
                ins->value_Source[2] == SOURCE_CONSTNUM) {
                
                int destIdx = ins->value_Index[0];
                if (destIdx < maxVars) {
                    isConstant[destIdx] = 1;
                    constValue[destIdx] = ins->value_Index[2];
                }
            }
            // 常量加常量
            else if (ins->opCode >= LLVM__ADD && ins->opCode <= LLVM__REM &&
                     ins->valuesSize >= 3 &&
                     ins->value_Source[0] == SOURCE_LOCAL && ins->value_Index[0] >= 0 &&
                     ins->value_Source[1] == SOURCE_CONSTNUM &&
                     ins->value_Source[2] == SOURCE_CONSTNUM) {
                
                int destIdx = ins->value_Index[0];
                if (destIdx < maxVars) {
                    isConstant[destIdx] = 1;
                    constValue[destIdx] = tryConstantFold(ins->opCode, 
                        ins->value_Index[1], ins->value_Index[2]);
                }
            }
        }
    }
    
    free(isConstant);
    free(constValue);
}

/**
 * 打印优化统计信息
 */
void printOptStats(OptStats* stats) {
    printf("\n=== Optimization Statistics ===\n");
    printf("Constants folded:        %d\n", stats->constantsFolded);
    printf("Dead instructions:       %d\n", stats->deadInstructionsRemoved);
    printf("CSE optimizations:       %d\n", stats->cseOptimizations);
    printf("Copies propagated:       %d\n", stats->copiesPropagated);
    printf("===============================\n\n");
}
