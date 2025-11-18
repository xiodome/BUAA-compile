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
    getBasicBlockEntry();
    getBasicBlocks();
    getBasicBlocksNextBlocks();

    fprintfLLVM();
}

/*
 *D:\\Workspace\\github\\BUAA-compile\\hw5_code generate_I\\Output\\
 */
void fprintfLLVM() {
    LLVM_IR = fopen("D:\\Workspace\\github\\BUAA-compile\\hw5_code generate_I\\Output\\llvm_ir.txt", "w");
    
    if (module->declaresSize)
        fprintf(LLVM_IR, "\t; declares:\n");
    for (int i = 0; i < module->declaresSize; i++) 
        fprintf(LLVM_IR, "%s\n", declareToString(i));
    
    if (module->stringConstsSize)
        fprintf(LLVM_IR, "\n\t; stringConsts:\n");
    for (int i = 0; i < module->stringConstsSize; i++)
        fprintf(LLVM_IR, "%s\n", stringConstToString(i));
    
    if (module->globalVarsSize)
        fprintf(LLVM_IR, "\n\t; globalVars:\n");
    for (int i = 0; i < module->globalVarsSize; i++)
        fprintf(LLVM_IR, "%s\n", globalVarToString(i));
    
    if (module->staticVarsSize)
        fprintf(LLVM_IR, "\n\t; staticVars:\n");
    for (int i = 0; i < module->staticVarsSize; i++)
        fprintf(LLVM_IR, "%s\n", staticVarToString(i));

    fprintf(LLVM_IR, "\n\n");
    for (int i = 0; i < module->functionsSize; i++) {
        fprintf(LLVM_IR, "\t; func:%s\n", module->functions[i]->functionName); 
        fprintf(LLVM_IR, "%s", functionToString(i));

        fprintf(LLVM_IR, " {\n"); 
        fprintfInsides(i);
        fprintf(LLVM_IR, "}\n"); 

        fprintf(LLVM_IR, "\n\n"); 
    }
    
    fclose(LLVM_IR);
}


void fprintfInsides(int funcIdx) {
    FuncInside** insides = module->functions[funcIdx]->insides;
    fprintf(LLVM_IR, "instruction Count: %d\n", module->functions[funcIdx]->insidesSize);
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
        if (insides[i]->isEntry) fprintf(LLVM_IR, "——⟶");
        else fprintf(LLVM_IR, "   ");
        fprintf(LLVM_IR, "%d  %s\n", insides[i]->index, insides[i]->content);
    }
}
*/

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
        free(function->insides[i]);
    }
    free(function->insides);
    function->insides = NULL;
}