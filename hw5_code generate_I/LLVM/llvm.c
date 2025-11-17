#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include"../global.h"

/*--------------GLOBAL--------------*/
FILE* LLVM_IR = NULL;
Module* module = NULL;

void LLVM() {
    initialModule();
    
    addStaticVar(1, 0, 0);
    addStaticVar(1, 1, 0);

    char* str = malloc(10 * sizeof(char));
    strcpy(str, "bingo \\n");
    addStringConst(8, str);

    fprintfLLVM();
}

/*
 *D:\\Workspace\\github\\BUAA-compile\\hw5_code generate_I\\Output\\
 */
void fprintfLLVM() {
    LLVM_IR = fopen("D:\\Workspace\\github\\BUAA-compile\\hw5_code generate_I\\Output\\llvm_ir.txt", "w");

    fprintf(LLVM_IR, "\t; declares:\n");
    for (int i = 0; i < module->declaresSize; i++) 
        fprintf(LLVM_IR, "%s\n", declareToString(i));
    
    fprintf(LLVM_IR, "\n\t; stringConsts:\n");
    for (int i = 0; i < module->stringConstsSize; i++)
        fprintf(LLVM_IR, "%s\n", stringConstToString(i));
    
    fprintf(LLVM_IR, "\n\t; globalVars:\n");
    for (int i = 0; i < module->globalVarsSize; i++)
        fprintf(LLVM_IR, "%s\n", globalVarToString(i));
    
    fprintf(LLVM_IR, "\n\t; staticVars:\n");
    for (int i = 0; i < module->staticVarsSize; i++)
        fprintf(LLVM_IR, "%s\n", staticVarToString(i));

    fprintf(LLVM_IR, "\n\n");
    for (int i = 0; i < module->functionsSize; i++) {
        fprintf(LLVM_IR, "\t; func:%s\n", module->functions[i]->functionName); 
        fprintf(LLVM_IR, "%s\n", functionToString(i));
        fprintf(LLVM_IR, "\n\n"); 
    }
    
    fclose(LLVM_IR);
}

void freeLLVM() {
    for (int i = 0; i < module->declaresSize; i++) {
        free(module->declares[i]->declareAramsType);
        free(module->declares[i]);
    }
    free(module->declares);

    for (int i = 0; i < module->stringConstsSize; i++) {
        free(module->stringConsts[i]->string);
        free(module->stringConsts[i]);
    }
    free(module->stringConsts);

    for (int i = 0; i < module->globalVarsSize; i++) {
        free(module->globalVars[i]->values);
        free(module->globalVars[i]);
    }
    free(module->globalVars);

    for (int i = 0; i < module->staticVarsSize; i++) {
        free(module->staticVars[i]->values);
        free(module->staticVars[i]);
    }
    free(module->staticVars);

    freeFunctions();

    module = NULL;
}

void freeFunctions() {
    for (int i = 0; i < module->functionsSize; i++) {
        free(module->functions[i]->functionArams);
        freeBasicBlock(module->functions[i]);
        free(module->functions[i]);
    }
    free(module->functions);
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
}