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

        midEndModule->midEndFunctions[i] = midEndFunction;
    }
}


MidEndBasicBlock** initialMergedBasicBlocks(int funcIdx, int* mergedBasicBlocksSize, int* mergedBasicBlocksCapacity) {
    int divisedBasicBlocksSize, divisedBasicBlocksCapacity;
    MidEndBasicBlock** divisedBasicBlocks = getDivisedBasicBlocks(funcIdx, &divisedBasicBlocksSize, &divisedBasicBlocksCapacity);
    
    getDivisedBasicBlocksNeighbors(divisedBasicBlocks, divisedBasicBlocksSize);
    
    MidEndBasicBlock** mergedBasicBlocks = getMergedBasicBlocks(divisedBasicBlocks, divisedBasicBlocksSize, mergedBasicBlocksSize, mergedBasicBlocksCapacity);
    
    return mergedBasicBlocks;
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
            if (instruction->opCode == LLVM__BR || instruction->opCode == LLVM__RET) {  // 一个基本块的结束
                MidEndBasicBlock* midEndBasicBlock = malloc(sizeof(MidEndBasicBlock));
                midEndBasicBlock->instructionsSize = 0;
                midEndBasicBlock->instructionsCapacity = j - lastIdx + 1 + 1;

                if (i == 0 && lastIdx == 0) {   // 第一个基本块 
                    midEndBasicBlock->instructionsCapacity -= 1;    // 没有标签
                    midEndBasicBlock->instructions = malloc(midEndBasicBlock->instructionsCapacity * sizeof(Instruction*));
                    midEndBasicBlock->labelNum = -1;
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


void getDivisedBasicBlocksNeighbors(MidEndBasicBlock** divisedBasicBlocks, int divisedBasicBlocksSize) {
    // 获取每个基本块后继节点
    for (int i = 0; i < divisedBasicBlocksSize; i++) {
        divisedBasicBlocks[i]->lastBlockIdxs = malloc(divisedBasicBlocksSize * sizeof(int)); // 顺便分配一下前驱节点空间

        Instruction* lastInstruction = divisedBasicBlocks[i]->instructions[divisedBasicBlocks[i]->instructionsSize - 1];
        if (lastInstruction->opCode == LLVM__BR) {
            if (lastInstruction->form == INS_SECOND_FORM) { // 无条件跳转
                int targetLabel = lastInstruction->value_Index[0];
                for (int j = 0; j < divisedBasicBlocksSize; j++) {
                    if (divisedBasicBlocks[j]->labelNum == targetLabel) {
                        divisedBasicBlocks[i]->nextBlockIdxs[0] = j;
                        break;
                    }
                }
            } else if (lastInstruction->form == INS_FIRST_FORM) { // 条件跳转
                int trueLabel = lastInstruction->value_Index[1];
                int falseLabel = lastInstruction->value_Index[2];
                for (int j = 0; j < divisedBasicBlocksSize; j++) {
                    if (divisedBasicBlocks[j]->labelNum == trueLabel) {
                        divisedBasicBlocks[i]->nextBlockIdxs[0] = j;
                    }
                    if (divisedBasicBlocks[j]->labelNum == falseLabel) {
                        divisedBasicBlocks[i]->nextBlockIdxs[1] = j;
                    }
                }
            }
        } else if (lastInstruction->opCode != LLVM__RET) printf("Error: Last instruction is neither BR nor RET!\n");
        
    }

    // 获取每个基本块前驱节点
    for (int i = 0; i < divisedBasicBlocksSize; i++) {
        if (divisedBasicBlocks[i]->nextBlockIdxs[0] != -1) {
            int nextIdx = divisedBasicBlocks[i]->nextBlockIdxs[0];
            divisedBasicBlocks[nextIdx]->lastBlockIdxs[divisedBasicBlocks[nextIdx]->lastBlockSize++] = i;
        }
        if (divisedBasicBlocks[i]->nextBlockIdxs[1] != -1) {
            int nextIdx = divisedBasicBlocks[i]->nextBlockIdxs[1];
            divisedBasicBlocks[nextIdx]->lastBlockIdxs[divisedBasicBlocks[nextIdx]->lastBlockSize++] = i;
        }
    }
}


MidEndBasicBlock** getMergedBasicBlocks(MidEndBasicBlock** divisedBasicBlocks, int divisedBasicBlocksSize, int* mergedBasicBlocksSize, int* mergedBasicBlocksCapacity) {
    // 暂时不实现，直接返回分割后的基本块
    (*mergedBasicBlocksSize) = divisedBasicBlocksSize;
    (*mergedBasicBlocksCapacity) = divisedBasicBlocksSize;
    MidEndBasicBlock** mergedBasicBlocks = malloc((*mergedBasicBlocksSize) * sizeof(MidEndBasicBlock*));
    for (int i = 0; i < divisedBasicBlocksSize; i++) {
        mergedBasicBlocks[i] = divisedBasicBlocks[i];
    }

    return mergedBasicBlocks;
}



void addInstructionToMidEndBasicBlock(MidEndBasicBlock* midEndBasicBlock, Instruction* instruction) {
    if (midEndBasicBlock->instructionsSize >= midEndBasicBlock->instructionsCapacity) {
        midEndBasicBlock->instructionsCapacity *= 2;
        midEndBasicBlock->instructions = realloc(midEndBasicBlock->instructions, midEndBasicBlock->instructionsCapacity * sizeof(Instruction*));
        if (midEndBasicBlock->instructions == NULL) printf("Instructions Memory allocation failed!\n");
    }
    
    midEndBasicBlock->instructions[midEndBasicBlock->instructionsSize++] = instruction;
    
}