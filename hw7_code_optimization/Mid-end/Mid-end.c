#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include"../global.h"

/*--------------GLOBAL--------------*/
FILE* MID_END = NULL;
MidEndMoudle* midEndModule = NULL;

char* temp1;

static void countIRInstruction(IRMetrics *metrics, const Instruction *instruction) {
    if (instruction->opCode == LLVM__LABEL) return;
    metrics->instructions++;
    if (instruction->opCode == LLVM__LOAD) metrics->loads++;
    if (instruction->opCode == LLVM__STORE) metrics->stores++;
    if (instruction->opCode == LLVM__ALLOCA) metrics->allocas++;
    if (instruction->opCode == LLVM__PHI) metrics->phis++;
    if (instruction->opCode >= LLVM__ADD && instruction->opCode <= LLVM__REM) metrics->arithmetic++;
}

static void countBaselineIR(void) {
    for (int i = 0; i < midEndModule->midEndFunctionsSize; ++i) {
        MidEndFunction *function = midEndModule->midEndFunctions[i];
        for (int j = 0; j < function->mergedBasicBlocksSize; ++j) {
            MidEndBasicBlock *block = function->mergedBasicBlocks[j];
            for (int k = 0; k < block->instructionsSize; ++k)
                countIRInstruction(&compilerMetrics.irBefore, block->instructions[k]);
        }
    }
    compilerMetrics.irAfter = compilerMetrics.irBefore;
}

static void countOptimizedIR(void) {
    compilerMetrics.irAfter = (IRMetrics){0};
    for (int i = 0; i < midEndModule->midEndFunctionsSize; ++i) {
        CFG *cfg = midEndModule->CFGs[i];
        for (int j = 0; j < cfg->CFGsize; ++j) {
            CFGBasicBlock *block = cfg->CFGBasicBlocks[j];
            if (!block->reachable) continue;
            compilerMetrics.irAfter.phis += block->phiInsSize;
            compilerMetrics.irAfter.instructions += block->phiInsSize;
            for (int k = 0; k < block->instructionsSize; ++k)
                countIRInstruction(&compilerMetrics.irAfter, block->instructions[k]);
        }
    }
}

void LLVMOptimization(int optimizationLevel_midend) {
    if (optimizationLevel_midend >= OPTIMIZATION_LEVEL_NONE) { // 最低级
        initialMidEndModule();  // 完成基本块的拆分和合并(翻译为MIPS时必须进行)

        //fprintfIsInLoop();
        fprintfLLVMOptimization();
        countBaselineIR();
        printf("Mid-end LEVEL_NONE optimization finished!\n");
        
    }

    if (optimizationLevel_midend >= OPTIMIZATION_LEVEL_BASIC) { // 基础
        initialCFGs();
        for(int i = 0; i < midEndModule->midEndFunctionsSize; i++) 
            dfsReachable(i, 0);
        getDoms();
        getImmDoms();
        getDomTree();
        getDF();
        getVarsAndDefs();
        getPhis();
        InsertPhiIns();
        
        mem2regRename();
        //flushInstructionVirtRegs();
        printf("\t\tmem2reg finish!\n");
        if (enableGVN) {
            GVN();
            printf("\t\tGVN finish!\n");
        }
        flushInstructionVirtRegs();
        countOptimizedIR();

        eliminatePhi();

        fprintfCFGs();
        printf("\tfprintCFGS finished!\n");
        fprintfMem2regInses();
        printf("\tfprintfMem2regInses finished!\n");

        // 直接替换 mergedBasicBlock
        exchangeMergedBasicBlock();
        //fprintfLLVMOptimization();
    }


    closeOutput(MID_END);
}

void fprintfLLVMOptimization() {
    MID_END = openDump("mid_end.txt");
    
    fprintfLLVMNotInstructions(MID_END);
    fprintf(MID_END, "\n");

    for (int i = 0, j = 0; i < module->functionsSize; i++) {
        if (module->functions[i]->isCalled == 0) continue;
        fprintf(MID_END, "; func:%s\n", module->functions[i]->functionName); 
        //fprintf(MID_END, "; virtRegCount:%d\n", module->functions[midEndModule->midEndFunctions[j]->llvmFuncIdx]->functionAramIdx); 
        {fprintf(MID_END, "%s", temp1 = functionToString(i)); free(temp1);}
        fprintf(MID_END, " {\n"); 

        for (int k = 0; k < midEndModule->midEndFunctions[j]->mergedBasicBlocksSize; k++) {
            //if (midEndModule->midEndFunctions[j]->mergedBasicBlocks[k]->isInLoop) 
                //fprintf(MID_END, "############################LOOP BLOCK############################\n");
            for (int l = 0; l < midEndModule->midEndFunctions[j]->mergedBasicBlocks[k]->instructionsSize; l++) {
                Instruction* instruction = midEndModule->midEndFunctions[j]->mergedBasicBlocks[k]->instructions[l];
                temp1 = instructionToString(instruction);
                if (!(temp1[0] == 'l' && temp1[1] == 'a' && temp1[2] == 'b')) fprintf(MID_END, "  ");   // 除了标签其他要缩进
                fprintf(MID_END, "%s\n", temp1);
                free(temp1);
            }
            /*
            fprintf(MID_END, "labelNum:%d\n", midEndModule->midEndFunctions[j]->mergedBasicBlocks[k]->labelNum);
            for(int x = 0; x < 2; x++) {
                if (midEndModule->midEndFunctions[j]->mergedBasicBlocks[k]->nextBlockIdxs[x] != -1) {
                    fprintf(MID_END, "Next Block labelNum:%d\n", midEndModule->midEndFunctions[j]->mergedBasicBlocks[midEndModule->midEndFunctions[j]->mergedBasicBlocks[k]->nextBlockIdxs[x]]->labelNum);
                }
            }
            for (int x = 0; x < midEndModule->midEndFunctions[j]->mergedBasicBlocks[k]->lastBlockSize; x++) {
                fprintf(MID_END, "  Last Block %d: labelNum:%d\n", x, midEndModule->midEndFunctions[j]->mergedBasicBlocks[midEndModule->midEndFunctions[j]->mergedBasicBlocks[k]->lastBlockIdxs[x]]->labelNum);
            }
            fprintf(MID_END, "\n");*/
        }

        fprintf(MID_END, " }\n"); 
        
        fprintf(MID_END, "\n\n");
        j++;
    }
}


void freeMidEnd(int optimizationLevel_midend) {
    if (optimizationLevel_midend >= OPTIMIZATION_LEVEL_NONE) freeMergedBlocks();
    if (optimizationLevel_midend >= OPTIMIZATION_LEVEL_BASIC) freeCFGs();
    free(midEndModule);
    midEndModule = NULL;
}


void fprintfIsInLoop() {
    FILE* ISINLOOP = openDump("isInLoop.txt");

    for (int i = 0, j = 0; i < module->functionsSize; i++) {
        if (module->functions[i]->isCalled == 0) continue;
        fprintf(ISINLOOP, "; func:%s\n", module->functions[i]->functionName); 
        
        fprintf(ISINLOOP, " {\n"); 

        for (int k = 0; k < midEndModule->midEndFunctions[j]->mergedBasicBlocksSize; k++) {
            fprintf(ISINLOOP, "block:%d, isInLoop:%d\n", k, midEndModule->midEndFunctions[j]->mergedBasicBlocks[k]->isInLoop);
        }

        fprintf(ISINLOOP, " }\n"); 
        fprintf(ISINLOOP, "\n\n");
        j++;
    }

    closeOutput(ISINLOOP);
}


