#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include"../global.h"


void initialMidEndModule() {
    midEndModule = malloc(sizeof(MidEndMoudle));
    
    initialMidEndFunctions();
}


void initialMidEndFunctions() {
    int calledFuncIdx[module->functionsSize];
    int calledFuncSize = 0;
    for (int i = 0; i < module->functionsSize; i++) {
        if (module->functions[i]->isCalled == 1)
            calledFuncIdx[calledFuncSize++] = i;
    }

    midEndModule->midEndFunctionsSize = calledFuncSize;
    midEndModule->midEndFunctions = malloc(calledFuncSize * sizeof(MidEndFunction*));

    for (int i = 0; i < calledFuncSize; i++) {
        MidEndFunction* midEndFunction = malloc(sizeof(MidEndFunction));
        Function* function = module->functions[calledFuncIdx[i]];

        midEndFunction->returnType = function->returnType;
        strcpy(midEndFunction->functionName, function->functionName);
        midEndFunction->functionAramsSize = function->functionAramsSize;
        if (function->functionAramsSize) midEndFunction->functionArams = malloc(function->functionAramsSize * sizeof(int));
        else midEndFunction->functionArams = NULL;
        for (int j = 0; j < function->functionAramsSize; j++) {
            midEndFunction->functionArams[j] = function->functionArams[j];
        }

        midEndFunction->mergedBasicBlocksSize = 0;
        midEndFunction->mergedBasicBlocksCapacity = 0;
        midEndFunction->mergedBasicBlocks = initialMergedBasicBlocks(calledFuncIdx[i], &midEndFunction->mergedBasicBlocksSize, &midEndFunction->mergedBasicBlocksCapacity);
        
        midEndFunction->llvmFuncIdx = calledFuncIdx[i];

        midEndModule->midEndFunctions[i] = midEndFunction;
    }
}


MidEndBasicBlock** initialMergedBasicBlocks(int funcIdx, int* mergedBasicBlocksSize, int* mergedBasicBlocksCapacity) {
    int divisedBasicBlocksSize, divisedBasicBlocksCapacity;
    MidEndBasicBlock** divisedBasicBlocks = getDivisedBasicBlocks(funcIdx, &divisedBasicBlocksSize, &divisedBasicBlocksCapacity);
    getBasicBlocksNeighbors(divisedBasicBlocks, divisedBasicBlocksSize);
    
    MidEndBasicBlock** mergedBasicBlocks = getMergedBasicBlocks(divisedBasicBlocks, divisedBasicBlocksSize, mergedBasicBlocksSize, mergedBasicBlocksCapacity);
    getBasicBlocksNeighbors(mergedBasicBlocks, (*mergedBasicBlocksSize));
    return mergedBasicBlocks;

    //(*mergedBasicBlocksSize) = divisedBasicBlocksSize; 
    //(*mergedBasicBlocksCapacity) = divisedBasicBlocksCapacity;
    //return divisedBasicBlocks;
}


MidEndBasicBlock** getDivisedBasicBlocks(int funcIdx, int* divisedBasicBlocksSize, int* divisedBasicBlocksCapacity) {
    *divisedBasicBlocksSize = 0;
    *divisedBasicBlocksCapacity = module->functions[funcIdx]->basicBlocksSize + 32;
    MidEndBasicBlock** divisedBasicBlocks = malloc((*divisedBasicBlocksCapacity) * sizeof(MidEndBasicBlock*));

    for (int i = 0; i < module->functions[funcIdx]->basicBlocksSize; i++) {
        BasicBlock* basicBlock = module->functions[funcIdx]->basicBlocks[i];

        int lastIdx = 0;
        for (int j = 0; j < basicBlock->instructionsSize; j++) {
            Instruction* instruction = basicBlock->instructions[j];
            if ((instruction->opCode == LLVM__BR || instruction->opCode == LLVM__RET)) {  // 一个基本块的结束
                // (j == basicBlock->instructionsSize - 1) &&  (不分割的条件)
                MidEndBasicBlock* midEndBasicBlock = malloc(sizeof(MidEndBasicBlock));
                midEndBasicBlock->instructionsSize = 0;
                midEndBasicBlock->instructionsCapacity = j - lastIdx + 1 + 1;

                if (i == 0 && lastIdx == 0) {   // 第一个基本块 
                    midEndBasicBlock->instructionsCapacity -= 1;    // 没有标签
                    midEndBasicBlock->instructions = malloc(midEndBasicBlock->instructionsCapacity * sizeof(Instruction*));
                    midEndBasicBlock->labelNum = 0;
                } else {
                    midEndBasicBlock->instructions = malloc(midEndBasicBlock->instructionsCapacity * sizeof(Instruction*));
                    if (lastIdx == 0) {
                        addInstructionToMidEndBasicBlock(midEndBasicBlock, basicBlock->labelInstruction);
                        midEndBasicBlock->labelNum = basicBlock->labelInstruction->value_Index[0];
                    } else {
                        midEndBasicBlock->labelNum = basicBlock->instructions[lastIdx]->value_Index[0];
                    }
                }
                midEndBasicBlock->lastBlockSize = 0;
                midEndBasicBlock->lastBlockIdxs = NULL;
                midEndBasicBlock->nextBlockIdxs[0] = midEndBasicBlock->nextBlockIdxs[1] = -1;

                if (basicBlock->isInLoop) midEndBasicBlock->isInLoop = 1;
                else midEndBasicBlock->isInLoop = 0;

                for (int k = lastIdx; k <= j; k++)
                    addInstructionToMidEndBasicBlock(midEndBasicBlock, basicBlock->instructions[k]);  
                    

                if ((*divisedBasicBlocksSize) >= (*divisedBasicBlocksCapacity)) {
                    (*divisedBasicBlocksCapacity) *= 2;
                    divisedBasicBlocks = realloc(divisedBasicBlocks, (*divisedBasicBlocksCapacity) * sizeof(MidEndBasicBlock*));
                    if (divisedBasicBlocks == NULL) printf("Divised Basic Blocks Memory allocation failed!\n");
                }
                divisedBasicBlocks[(*divisedBasicBlocksSize)++] = midEndBasicBlock;
                lastIdx = j + 1;
            }
        }
    }

    return divisedBasicBlocks;
}


MidEndBasicBlock** getMergedBasicBlocks(MidEndBasicBlock** divisedBasicBlocks, int divisedBasicBlocksSize, int* mergedBasicBlocksSize, int* mergedBasicBlocksCapacity) {
    (*mergedBasicBlocksSize) = 0;
    (*mergedBasicBlocksCapacity) = divisedBasicBlocksSize;
    MidEndBasicBlock** mergedBasicBlocks = malloc((*mergedBasicBlocksCapacity) * sizeof(MidEndBasicBlock*));

    // 标记哪些块被合并了
    int* merged = calloc(divisedBasicBlocksSize, sizeof(int));  // 0 = 未合并

    // 多次遍历直到没有可合并的块（处理连续合并）
    int changed = 1;
    while (changed) {
        changed = 0;
        for (int i = 0; i < divisedBasicBlocksSize; i++) {
            if (merged[i] || divisedBasicBlocks[i] == NULL) continue;
            
            if (divisedBasicBlocks[i]->lastBlockSize != 1) continue; // 不止一个前驱，不会合并

            int lastBlockIdx = divisedBasicBlocks[i]->lastBlockIdxs[0];
            if (merged[lastBlockIdx] || divisedBasicBlocks[lastBlockIdx] == NULL) continue;

            if (divisedBasicBlocks[lastBlockIdx]->nextBlockIdxs[0] == i     // 唯一后继可以合并
                && divisedBasicBlocks[lastBlockIdx]->nextBlockIdxs[1] == -1) {
                    // 将前驱加到后继
                    free(divisedBasicBlocks[i]->lastBlockIdxs);
                    divisedBasicBlocks[i]->lastBlockSize = divisedBasicBlocks[lastBlockIdx]->lastBlockSize;
                    divisedBasicBlocks[i]->lastBlockIdxs = malloc(divisedBasicBlocks[i]->lastBlockSize * sizeof(int));
                    for (int j = 0; j < divisedBasicBlocks[i]->lastBlockSize; j++) {
                        divisedBasicBlocks[i]->lastBlockIdxs[j] = divisedBasicBlocks[lastBlockIdx]->lastBlockIdxs[j];
                        int lastIdx = divisedBasicBlocks[lastBlockIdx]->lastBlockIdxs[j];
                        if (divisedBasicBlocks[lastIdx]->nextBlockIdxs[0] == lastBlockIdx) 
                            divisedBasicBlocks[lastIdx]->nextBlockIdxs[0] = i;
                        if (divisedBasicBlocks[lastIdx]->nextBlockIdxs[1] == lastBlockIdx) 
                            divisedBasicBlocks[lastIdx]->nextBlockIdxs[1] = i;
                    }

                    // 去除跳转和标签指令
                    divisedBasicBlocks[lastBlockIdx]->instructionsSize--;
                    for (int j = 1; j < divisedBasicBlocks[i]->instructionsSize; j++)
                        addInstructionToMidEndBasicBlock(divisedBasicBlocks[lastBlockIdx], divisedBasicBlocks[i]->instructions[j]);

                    // 交换指令
                    // 确保先释放后继指令内存，再交换指令
                    free(divisedBasicBlocks[i]->instructions);
                    divisedBasicBlocks[i]->instructions = divisedBasicBlocks[lastBlockIdx]->instructions;
                    divisedBasicBlocks[i]->instructionsSize = divisedBasicBlocks[lastBlockIdx]->instructionsSize;
                    divisedBasicBlocks[i]->instructionsCapacity = divisedBasicBlocks[lastBlockIdx]->instructionsCapacity;
                    divisedBasicBlocks[i]->labelNum = divisedBasicBlocks[lastBlockIdx]->labelNum;
                    
                    // 若有任意块合并前为循环内，合并后的块也为循环内
                    
                    int front = divisedBasicBlocks[lastBlockIdx]->isInLoop, back = divisedBasicBlocks[i]->isInLoop;
                    /*divisedBasicBlocks[i]->isInLoop = (!front && !back) ? 0 :
                                                      (front && back) ? 1 :
                                                      (front && !back) ? 2 :
                                                      (!front && back) ? 3 : -1;*/
                    // 实际上只有两个块均为循环内，合并之后的块也在循环内(一个在一个不在的情况只有break，而且一定是前在后不在)
                    divisedBasicBlocks[i]->isInLoop = (front && back) ? 1 : 0;


                    merged[lastBlockIdx] = 1;
                    changed = 1;
                    divisedBasicBlocks[lastBlockIdx] = NULL;
                }
        }
    }

    for (int i = 0; i < divisedBasicBlocksSize; i++) {
        if (divisedBasicBlocks[i] == NULL || merged[i]) continue;
        MidEndBasicBlock* mergedBasicBlock = divisedBasicBlocks[i];
        free(divisedBasicBlocks[i]->lastBlockIdxs); // 后面重构
        divisedBasicBlocks[i]->lastBlockSize = 0;
        mergedBasicBlocks[(*mergedBasicBlocksSize)++] = mergedBasicBlock;
    }

    return mergedBasicBlocks;
}


void getBasicBlocksNeighbors(MidEndBasicBlock** basicBlocks, int basicBlocksSize) {
    // 获取每个基本块后继节点
    for (int i = 0; i < basicBlocksSize; i++) {
        basicBlocks[i]->lastBlockIdxs = malloc(basicBlocksSize * sizeof(int)); // 顺便分配一下前驱节点空间

        Instruction* lastInstruction = basicBlocks[i]->instructions[basicBlocks[i]->instructionsSize - 1];
        if (lastInstruction->opCode == LLVM__BR) {
            if (lastInstruction->form == INS_SECOND_FORM) { // 无条件跳转
                int targetLabel = lastInstruction->value_Index[0];
                for (int j = 0; j < basicBlocksSize; j++) {
                    if (basicBlocks[j]->labelNum == targetLabel) {
                        basicBlocks[i]->nextBlockIdxs[0] = j;
                        break;
                    }
                }
            } else if (lastInstruction->form == INS_FIRST_FORM) { // 条件跳转
                int trueLabel = lastInstruction->value_Index[1];
                int falseLabel = lastInstruction->value_Index[2];
                for (int j = 0; j < basicBlocksSize; j++) {
                    if (basicBlocks[j]->labelNum == trueLabel) {
                        basicBlocks[i]->nextBlockIdxs[0] = j;
                    }
                    if (basicBlocks[j]->labelNum == falseLabel) {
                        basicBlocks[i]->nextBlockIdxs[1] = j;
                    }
                }
            }
        } else if (lastInstruction->opCode != LLVM__RET) printf("Error: Last instruction is neither BR nor RET!\n");
        
    }

    // 获取每个基本块前驱节点
    for (int i = 0; i < basicBlocksSize; i++) {
        if (basicBlocks[i]->nextBlockIdxs[0] != -1) {
            int nextIdx = basicBlocks[i]->nextBlockIdxs[0];
            basicBlocks[nextIdx]->lastBlockIdxs[basicBlocks[nextIdx]->lastBlockSize++] = i;
        }
        if (basicBlocks[i]->nextBlockIdxs[1] != -1) {
            int nextIdx = basicBlocks[i]->nextBlockIdxs[1];
            basicBlocks[nextIdx]->lastBlockIdxs[basicBlocks[nextIdx]->lastBlockSize++] = i;
        }
    }
}


void addInstructionToMidEndBasicBlock(MidEndBasicBlock* midEndBasicBlock, Instruction* instruction) {
    if (midEndBasicBlock->instructionsSize >= midEndBasicBlock->instructionsCapacity) {
        midEndBasicBlock->instructionsCapacity *= 2;
        midEndBasicBlock->instructions = realloc(midEndBasicBlock->instructions, midEndBasicBlock->instructionsCapacity * sizeof(Instruction*));
        if (midEndBasicBlock->instructions == NULL) printf("Instructions Memory allocation failed!\n");
    }
    
    midEndBasicBlock->instructions[midEndBasicBlock->instructionsSize++] = instruction;
    
}


void freeMergedBlocks() {
    for (int i = 0; i < midEndModule->midEndFunctionsSize; i++) {
        free(midEndModule->midEndFunctions[i]->functionArams);
        for (int j = 0; j < midEndModule->midEndFunctions[i]->mergedBasicBlocksSize; j++) {
            free(midEndModule->midEndFunctions[i]->mergedBasicBlocks[j]->instructions);
            free(midEndModule->midEndFunctions[i]->mergedBasicBlocks[j]->lastBlockIdxs);
            free(midEndModule->midEndFunctions[i]->mergedBasicBlocks[j]);
        }
        free(midEndModule->midEndFunctions[i]->mergedBasicBlocks);
        free(midEndModule->midEndFunctions[i]);
    }
    free(midEndModule->midEndFunctions);
}