#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include"../global.h"

/*--------------GLOBAL--------------*/
FILE* LLVM_IR = NULL;
Module* module = NULL;
int funcDefIdx = 0;

void LLVM() {
    initialModule();

    LLVMCompUnit(CompUnit);
    LLVMBasicBlock();
    printf("LLVM Part.1 finished!\n");

    LLVMGenerate();
    printf("LLVM Part.2 finished!\n");

    fprintfLLVM();
}

/*
 *D:\\Workspace\\github\\BUAA-compile\\hw7_code_optimization\\Output\\
 */
char* temp;
void fprintfLLVM() {
    LLVM_IR = fopen("D:\\Workspace\\github\\BUAA-compile\\hw7_code_optimization\\Output\\llvm_ir.txt", "w");
    
    //fprintf(LLVM_IR, "source_filename = \"main.c\"\n");  
    //fprintf(LLVM_IR, "target datalayout = \"e-m:e-p270:32:32-p271:32:32-p272:64:64-i64:64-f80:128-n8:16:32:64-S128\"\n"); 
    //fprintf(LLVM_IR, "target triple = \"x86_64-pc-linux-gnu\"\n\n");

    fprintfLLVMNotInstructions(LLVM_IR);

    fprintf(LLVM_IR, "\n\n");
    for (int i = 0; i < module->functionsSize; i++) {
        if (module->functions[i]->isCalled == 0) continue;
        fprintf(LLVM_IR, "; func:%s\n", module->functions[i]->functionName); 
        {fprintf(LLVM_IR, "%s", temp = functionToString(i)); free(temp);}

        fprintf(LLVM_IR, " {\n"); 
        //fprintfInsides(i);
        //fprintfLevelQueue(i);
        fprintfInstructions(i);
        fprintf(LLVM_IR, "}\n"); 

        //fprintf(LLVM_IR, "----------Instructions----------\n");
        //fprintfInstructions(i);
        //fprintf(LLVM_IR, "***************END***************\n");
        fprintf(LLVM_IR, "\n\n"); 
    }
    
    fclose(LLVM_IR);
}


void fprintfLLVMNotInstructions(FILE* OUTPUT) {
    if (module->declaresSize)
        fprintf(OUTPUT, "; declares:\n");
    for (int i = 0; i < module->declaresSize; i++) 
        {fprintf(OUTPUT, "%s\n", temp = declareToString(i)); free(temp);}
    
    if (module->stringConstsSize)
        fprintf(OUTPUT, "\n; stringConsts:\n");
    for (int i = 0; i < module->stringConstsSize; i++)
        {fprintf(OUTPUT, "%s\n", temp = stringConstToString(i)); free(temp);}
    
    if (module->globalVarsSize)
        fprintf(OUTPUT, "\n; globalVars:\n");
    for (int i = 0; i < module->globalVarsSize; i++)
        {fprintf(OUTPUT, "%s\n", temp = globalVarToString(i)); free(temp);}
    
    if (module->staticVarsSize)
        fprintf(OUTPUT, "\n; staticVars:\n");
    for (int i = 0; i < module->staticVarsSize; i++)
        {fprintf(OUTPUT, "%s\n", temp = staticVarToString(i)); free(temp);}
}


void fprintfInsides(int funcIdx) {
    FuncInside** insides = module->functions[funcIdx]->insides;
    fprintf(LLVM_IR, "inside Count: %d\n", module->functions[funcIdx]->insidesSize);
    for (int i = 0; i < module->functions[funcIdx]->basicBlocksSize; i++) {
        fprintf(LLVM_IR, "BasicBlock:%d begin\n", i);
        for (int j = module->functions[funcIdx]->basicBlocks[i]->startIdx; j <= module->functions[funcIdx]->basicBlocks[i]->endIdx; j++) {
            if (insides[j]->isEntry) fprintf(LLVM_IR, "——⟶");
            else fprintf(LLVM_IR, "   ");
            fprintf(LLVM_IR, "%d  %s\n", insides[j]->index, insides[j]->content);
        }
        fprintf(LLVM_IR, "out Blocks :");
        for (int j = 0; j < 2 && module->functions[funcIdx]->basicBlocks[i]->nextBlock[j] != -1; j++)
            fprintf(LLVM_IR, "Block%d ", module->functions[funcIdx]->basicBlocks[i]->nextBlock[j]);
        fprintf(LLVM_IR, "\nBasicBlock:%d end\n\n", i);
    }
}
/*

void fprintfInsides(int funcIdx) {
    FuncInside** insides = module->functions[funcIdx]->insides;
    for (int i = 0; i < module->functions[funcIdx]->insidesSize; i++) {
        if (insides[i]->isEntry) fprintf(LLVM_IR, "\n——⟶");
        else fprintf(LLVM_IR, "   ");
        fprintf(LLVM_IR, "%d  %s\n", insides[i]->index, insides[i]->content);
    }
}
 */   


void fprintfLevelQueue(int funcIdx) {
    int size = module->functions[funcIdx]->functionLevelQueueEnd;
    for (int i = 0; i < size; i++) {
        if (module->functions[funcIdx]->functionLevelQueue[1][i] == STACK_LEVEL_IN) fprintf(LLVM_IR, "IN: ");
        else fprintf(LLVM_IR, "OUT: ");
        int idx = module->functions[funcIdx]->functionLevelQueue[0][i];
        if (idx >= 0) fprintf(LLVM_IR, "%d  %s\n", idx, module->functions[funcIdx]->insides[idx]->content);
        else fprintf(LLVM_IR, "%d\n", idx);
    }
}

void fprintfInstructions(int funcIdx) {
    //printf("funcName:%s\n",module->functions[funcIdx]->functionName);
    for (int i = 0; i < module->functions[funcIdx]->basicBlocksSize; i++) {
        //fprintf(LLVM_IR, "BasicBlock:%d begin\n", i);
        //if (module->functions[funcIdx]->basicBlocks[i]->isInLoop) 
            //fprintf(LLVM_IR, "############################LOOP BLOCK############################\n");

        if (module->functions[funcIdx]->basicBlocks[i]->labelInstruction->modifier != INS_IS_NOT_LABEL) {
            temp = instructionToString(module->functions[funcIdx]->basicBlocks[i]->labelInstruction);
            fprintf(LLVM_IR, "%s\n", temp);optimizationLevel_midend=!(idx||tokenCount);
            free(temp);
        }

        for (int j = 0; j < module->functions[funcIdx]->basicBlocks[i]->instructionsSize; j++) {
            Instruction* instruction = module->functions[funcIdx]->basicBlocks[i]->instructions[j];
            //printf("    %s\n", instructionToString(instruction));
            temp = instructionToString(instruction);
            if (!(temp[0] == 'l' && temp[1] == 'a' && temp[2] == 'b')) fprintf(LLVM_IR, "  ");   // 除了标签其他要缩进
            fprintf(LLVM_IR, "%s\n", temp);
            free(temp);
        }
        //fprintf(LLVM_IR, "BasicBlock:%d end\n\n", i);
    }
}

void freeLLVM() {
    
    for (int i = 0; i < module->declaresSize; i++) {
        free(module->declares[i]->declareAramsType);
        free(module->declares[i]);
    }
    free(module->declares);
    module->declares = NULL;
    
    
    for (int i = 0; i < module->stringConstsSize; i++) {
        free(module->stringConsts[i]->string);
        free(module->stringConsts[i]);
    }
    free(module->stringConsts);
    module->stringConsts = NULL;

    for (int i = 0; i < module->globalVarsSize; i++) {
        free(module->globalVars[i]->values);
        free(module->globalVars[i]);
    }
    free(module->globalVars);
    module->globalVars = NULL;

    for (int i = 0; i < module->staticVarsSize; i++) {
        free(module->staticVars[i]->values);
        free(module->staticVars[i]);
    }
    free(module->staticVars);
    module->staticVars = NULL;

    freeFunctions();

    module = NULL;
}

void freeFunctions() {
    for (int i = 0; i < module->functionsSize; i++) {
        free(module->functions[i]->functionArams);
        freeFunctionInsides(module->functions[i]);        
        freeBasicBlock(module->functions[i]);
        free(module->functions[i]->functionLevelQueue[0]);
        free(module->functions[i]->functionLevelQueue[1]);
        free(module->functions[i]->functionLevelQueue);
        free(module->functions[i]);
    }
    free(module->functions);
    module->functions = NULL;
}

void freeBasicBlock(Function* function) {
    for (int i = 0; i < function->basicBlocksSize; i++) {
        for (int j = 0; j < function->basicBlocks[i]->instructionsSize; j++) {
            free(function->basicBlocks[i]->instructions[j]);
        }
        free(function->basicBlocks[i]->instructions);
        free(function->basicBlocks[i]);
    }
    free(function->basicBlocks);
    function->basicBlocks = NULL;
}

void freeFunctionInsides(Function* function) {
    for (int i = 0; i < function->insidesSize; i++) {
        function->insides[i] = NULL;
        //free(function->insides[i]);
    }
    free(function->insides);
    function->insides = NULL;
}