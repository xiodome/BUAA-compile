#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include"../global.h"

void initialMipsMoudle() {
    mipsMoudle = malloc(sizeof(MIPSMoudle));
    initialData();      // 初始化Data段
    initialRoData();    // 初始化RoData段
    initialText();      // 初始化Text段
}

void initialData() {
    mipsMoudle->Data = malloc(sizeof(MIPSData));

    mipsMoudle->Data->globalVarsSize = 0;
    mipsMoudle->Data->globalVars = malloc(module->globalVarsSize * sizeof(MIPSVar*));

    mipsMoudle->Data->globalArrayVarsSize = 0;
    mipsMoudle->Data->globalArrayVars = malloc(module->globalVarsSize * sizeof(MIPSVar*));

    for (int i = 0; i < module->globalVarsSize; i++) {  // 全局变量及数组
        if (module->globalVars[i]->varModifier == LLVM__dso_local__global) {
            MIPSVar* newVar = newMIPSVar(module->globalVars[i]->varName, module->globalVars[i]->valuesSize, module->globalVars[i]->values, module->globalVars[i]->isAllzero);
            if (module->globalVars[i]->varType == LLVM__I32) 
                mipsMoudle->Data->globalVars[mipsMoudle->Data->globalVarsSize++] = newVar;
            else if (module->globalVars[i]->varType == LLVM__I32_ARRAY) 
                mipsMoudle->Data->globalArrayVars[mipsMoudle->Data->globalArrayVarsSize++] = newVar;
        }      
    }


    mipsMoudle->Data->staticVarsSize = 0;
    mipsMoudle->Data->staticVars = malloc(module->staticVarsSize * sizeof(MIPSVar*));

    mipsMoudle->Data->staticArrayVarsSize = 0;
    mipsMoudle->Data->staticArrayVars = malloc(module->staticVarsSize * sizeof(MIPSVar*));

    for (int i = 0; i < module->staticVarsSize; i++) {  // 静态变量及数组
        MIPSVar* newVar = newMIPSVar(module->staticVars[i]->varName, module->staticVars[i]->valuesSize, module->staticVars[i]->values, module->staticVars[i]->isAllzero);
        if (module->staticVars[i]->varType == LLVM__I32)
            mipsMoudle->Data->staticVars[mipsMoudle->Data->staticVarsSize++] = newVar;
        else if (module->staticVars[i]->varType == LLVM__I32_ARRAY)
            mipsMoudle->Data->staticArrayVars[mipsMoudle->Data->staticArrayVarsSize++] = newVar;
    }
}


void initialRoData() {
    mipsMoudle->RoData = malloc(sizeof(MIPSRoData));

    mipsMoudle->RoData->globalConstVarsSize = 0;
    mipsMoudle->RoData->globalConstVars = malloc(module->globalVarsSize * sizeof(MIPSVar*));

    mipsMoudle->RoData->globalConstArrayVarsSize = 0;
    mipsMoudle->RoData->globalConstArrayVars = malloc(module->globalVarsSize * sizeof(MIPSVar*));

    for (int i = 0; i < module->globalVarsSize; i++) {  // 全局常量及数组
        if (module->globalVars[i]->varModifier == LLVM__dso_local__constant) {
            MIPSVar* newVar = newMIPSVar(module->globalVars[i]->varName, module->globalVars[i]->valuesSize, module->globalVars[i]->values, module->globalVars[i]->isAllzero);
            if (module->globalVars[i]->varType == LLVM__I32) 
                mipsMoudle->RoData->globalConstVars[mipsMoudle->RoData->globalConstVarsSize++] = newVar;
            else if (module->globalVars[i]->varType == LLVM__I32_ARRAY)
                mipsMoudle->RoData->globalConstArrayVars[mipsMoudle->RoData->globalConstArrayVarsSize++] = newVar;
        }
    }


    mipsMoudle->RoData->strConstsSize = module->stringConstsSize;
    mipsMoudle->RoData->strConsts = malloc(module->stringConstsSize * sizeof(MIPSStrConst*));

    for (int i = 0; i < module->stringConstsSize; i++) {
        MIPSStrConst* newStrConst = malloc(sizeof(MIPSStrConst));
        sprintf(newStrConst->strConstName, ".str.%d", module->stringConsts[i]->stringNameCount);
        newStrConst->strConstContent = LLVMStringConstToMIPSStrConst(module->stringConsts[i]->string, module->stringConsts[i]->stringSize);
        mipsMoudle->RoData->strConsts[i] = newStrConst;
    }
}


void initialText() {
    mipsMoudle->Text = malloc(sizeof(MIPSText));
}


MIPSVar* newMIPSVar(char* varName, int varSize, int* value, int isAllZero) {
    MIPSVar* var = malloc(sizeof(MIPSVar));
    strcpy(var->varName, varName);
    var->isAllZero = isAllZero;
    var->varSize = varSize;
    var->value = malloc(var->varSize * sizeof(int));
    for (int i = 0; i < var->varSize; i++) var->value[i] = value[i];
    return var;
}

char* LLVMStringConstToMIPSStrConst(char* LLVMString, int LLVMStringSize) {
    char* mipsStr = malloc(LLVMStringSize * sizeof(char));
    int mipsStrIdx = 0;
    // 处理 \00 和 \0A
    for (int i = 0; i < strlen(LLVMString); i++) {
        if (i < strlen(LLVMString) - 2) {
            if (LLVMString[i] == '\\' && LLVMString[i + 1] == '0' && LLVMString[i + 2] == '0') { // \00
                i += 2; continue;
            } else if (LLVMString[i] == '\\' && LLVMString[i + 1] == '0' && LLVMString[i + 2] == 'A') { // \0A
                mipsStr[mipsStrIdx++] = '\\'; mipsStr[mipsStrIdx++] = '\n'; i += 2; continue;
            }
        }
        mipsStr[mipsStrIdx++] = LLVMString[i];
    }
    mipsStr[mipsStrIdx] = '\0';  // 不要忘记置0
    return mipsStr;
}