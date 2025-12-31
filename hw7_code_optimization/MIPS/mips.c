#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include"../global.h"

/*--------------GLOBAL--------------*/
FILE* MIPS = NULL;
MIPSMoudle* mipsMoudle = NULL;

void Mips() {
    initialMipsMoudle();
    if (optimizationLevel_backend >= OPTIMIZATION_LEVEL_BASIC) {
        initialAnalysisMoudle();
        
        for (int i = 0; i < midEndModule->midEndFunctionsSize; i++) {
            manageUseAndDef(i); 
            blockAnalysis(i); 
            for (int j = 0; j < midEndModule->midEndFunctions[i]->mergedBasicBlocksSize; j++) insAnalysis(i, j);
            getConflictGraph(i);
            simplifyConflictGraph(i);
            paintReg(i);
            int times = 0;
            while (analysisMoudle->analysisFuncs[i]->conflictGraph->unColorsCount > 0 && times < 0) { times++;
                //printf("func:%d!\n", i);
                rewriteIR(i);
                // 先对整理后的进行flush
                flushrewriteIR(i);
                
                freeAnalysisFunc(i);
                initialAnalysisFunc(i);
                manageUseAndDef(i); 
                blockAnalysis(i);
                for (int j = 0; j < midEndModule->midEndFunctions[i]->mergedBasicBlocksSize; j++) insAnalysis(i, j);
                getConflictGraph(i);
                simplifyConflictGraph(i);
                paintReg(i);
            }
            fprintfLLVMOptimization();
        }
            
        fprintfVarAnalysis();
    }
    

    printf("MIPS Part.1 finished!\n");
    MIPSGenerate();
    printf("MIPS Part.2 finished!\n");

    fprintfMIPS();
    fclose(MIPS);
}

/*
 *D:\\Workspace\\github\\BUAA-compile\\hw7_code_optimization\\Output\\
 */
void fprintfMIPS() {
    MIPS = fopen("D:\\Workspace\\github\\BUAA-compile\\hw7_code_optimization\\Output\\mips.txt", "w"); 
    char* temp;
    
    // Data 段
    fprintf(MIPS, ".data\n");
    if (mipsMoudle->Data->globalVarsSize) fprintf(MIPS, "\n\t#全局变量\n");
    for (int i = 0; i < mipsMoudle->Data->globalVarsSize; i++)
        {fprintf(MIPS, "\t%s\n", temp = MIPSVarToString(mipsMoudle->Data->globalVars[i])); free(temp); }
    if (mipsMoudle->Data->globalArrayVarsSize) fprintf(MIPS, "\n\t#全局数组\n");
    for (int i = 0; i < mipsMoudle->Data->globalArrayVarsSize; i++)
        {fprintf(MIPS, "\t%s\n", temp = MIPSVarToString(mipsMoudle->Data->globalArrayVars[i])); free(temp); }
    if (mipsMoudle->Data->staticVarsSize) fprintf(MIPS, "\n\t#静态变量\n");
    for (int i = 0; i < mipsMoudle->Data->staticVarsSize; i++)
        {fprintf(MIPS, "\t%s\n", temp = MIPSVarToString(mipsMoudle->Data->staticVars[i])); free(temp); }
    if (mipsMoudle->Data->staticArrayVarsSize) fprintf(MIPS, "\n\t#静态数组\n");
    for (int i = 0; i < mipsMoudle->Data->staticArrayVarsSize; i++)
        {fprintf(MIPS, "\t%s\n", temp = MIPSVarToString(mipsMoudle->Data->staticArrayVars[i])); free(temp); }


    // RoData 段
    if (mipsMoudle->RoData->globalConstVarsSize || mipsMoudle->RoData->globalConstArrayVarsSize 
        || mipsMoudle->RoData->strConstsSize)
        { //fprintf(MIPS, "\n\n.rodata\n");
        fprintf(MIPS, "\n#破 MARS 没有 .rodata 段\n"); }
    if (mipsMoudle->RoData->globalConstVarsSize) fprintf(MIPS, "\n\t#全局常量\n");
    for (int i = 0; i < mipsMoudle->RoData->globalConstVarsSize; i++)
        {fprintf(MIPS, "\t%s\n", temp = MIPSVarToString(mipsMoudle->RoData->globalConstVars[i])); free(temp); }
    if (mipsMoudle->RoData->globalConstArrayVarsSize) fprintf(MIPS, "\n\t#常量数组\n");
    for (int i = 0; i < mipsMoudle->RoData->globalConstArrayVarsSize; i++)
        {fprintf(MIPS, "\t%s\n", temp = MIPSVarToString(mipsMoudle->RoData->globalConstArrayVars[i])); free(temp); }
    if (mipsMoudle->RoData->strConstsSize) fprintf(MIPS, "\n\t#字符串常量\n");
    for (int i = 0; i < mipsMoudle->RoData->strConstsSize; i++)
        {fprintf(MIPS, "\t%s\n", temp = MIPSStrConstToString(mipsMoudle->RoData->strConsts[i])); free(temp); }

    // Text 段
    fprintf(MIPS, "\n\n.text\n");
    fprintf(MIPS, ".globl main\n");    // 必须有这行
    for (int i = mipsMoudle->Text->mipsFuncsSize - 1; i >= 0; i--) {    //  反过来输出，先是main  
        fprintf(MIPS, "#######%s BEGIN#######\n", mipsMoudle->Text->mipsFuncs[i]->funcName);
        fprintf(MIPS, "%s:\n", mipsMoudle->Text->mipsFuncs[i]->funcName);
        fprintfMipsFunc(i);
        //fprintfRegVirt(i);
        fprintf(MIPS, "#######%s END#######\n", mipsMoudle->Text->mipsFuncs[i]->funcName);
        fprintf(MIPS, "\n\n\n");
    }
    
}


void fprintfMipsFunc(int funcIdx) {
    MIPSFunc* func = mipsMoudle->Text->mipsFuncs[funcIdx];
    char* temp;


    // 函数序言
    for (int i = 0; i < func->funcHeadSize; i++) //
        { fprintf(MIPS, "\t%s\n", temp = MIPSInstructionToString(func->funcHead[i])); free(temp); }

    // 函数主体
    for (int i = 0; i < func->basicBlocksSize; i++) {
        for (int j = 0; j < func->basicBlocks[i]->instructionsSize; j++) {
            MIPSInstruction* ins = func->basicBlocks[i]->instructions[j];
            if (ins->opCode != MIPS__LABEL) fprintf(MIPS, "\t"); // 标签不用缩进
            fprintf(MIPS, "%s\n", temp = MIPSInstructionToString(ins));
            //printf("%d %d %s\n", i, j, temp);
            free(temp);
        }
        fprintf(MIPS, "\n");
    }

    // 函数尾声
    fprintf(MIPS, "%s\n", temp = MIPSInstructionToString(func->funcTail[0])); free(temp);
    fprintf(MIPS, "\t%s\n", temp = MIPSInstructionToString(func->funcTail[1])); free(temp);
    fprintf(MIPS, "\t%s\n", temp = MIPSInstructionToString(func->funcTail[2])); free(temp);
    if (funcIdx < mipsMoudle->Text->mipsFuncsSize - 1)  // main函数只有三条尾声
        { fprintf(MIPS, "\t%s\n", temp = MIPSInstructionToString(func->funcTail[3])); free(temp); }
}

void fprintfRegVirt(int funcIdx) {
    MIPSFunc* func = mipsMoudle->Text->mipsFuncs[funcIdx];
    for (int i = 0; i < func->virtRegsSize; i++) {
        fprintf(MIPS, "virtReg:%%%d leftCall:%d isInLoop:%d\n", 
            func->virtRegs[i]->virtRegNum, func->virtRegs[i]->leftCall, func->virtRegs[i]->isInLoop);
    }
    fprintf(MIPS, "\n");
}


void freeMIPS() {
    // Data 段
    for(int i = 0; i < mipsMoudle->Data->globalVarsSize; i++)
        {free(mipsMoudle->Data->globalVars[i]->value); free(mipsMoudle->Data->globalVars[i]); }
    free(mipsMoudle->Data->globalVars);
    for (int i = 0; i < mipsMoudle->Data->globalArrayVarsSize; i++)
        {free(mipsMoudle->Data->globalArrayVars[i]->value); free(mipsMoudle->Data->globalArrayVars[i]); }
    free(mipsMoudle->Data->globalArrayVars);
    for(int i = 0; i < mipsMoudle->Data->staticVarsSize; i++)
        {free(mipsMoudle->Data->staticVars[i]->value); free(mipsMoudle->Data->staticVars[i]); }
    free(mipsMoudle->Data->staticVars);
    for (int i = 0; i < mipsMoudle->Data->staticArrayVarsSize; i++)
        {free(mipsMoudle->Data->staticArrayVars[i]->value); free(mipsMoudle->Data->staticArrayVars[i]); }
    free(mipsMoudle->Data->staticArrayVars);
    free(mipsMoudle->Data);

    // RoData段
    for(int i = 0; i < mipsMoudle->RoData->globalConstVarsSize; i++)
        {free(mipsMoudle->RoData->globalConstVars[i]->value); free(mipsMoudle->RoData->globalConstVars[i]); }
    free(mipsMoudle->RoData->globalConstVars);
    for (int i = 0; i < mipsMoudle->RoData->globalConstArrayVarsSize; i++)
        {free(mipsMoudle->RoData->globalConstArrayVars[i]->value); free(mipsMoudle->RoData->globalConstArrayVars[i]); }
    free(mipsMoudle->RoData->globalConstArrayVars);
    free(mipsMoudle->RoData);
    
    // Text段
    
    for(int i = 0; i < mipsMoudle->Text->mipsFuncsSize; i++) {
        //printf("%d\n", i);
        MIPSFunc* func = mipsMoudle->Text->mipsFuncs[i];
        // 函数基本块
        for (int j = 0; j < func->basicBlocksSize; j++) {
            for (int k = 0; k < func->basicBlocks[j]->instructionsSize; k++) {
                free(func->basicBlocks[j]->instructions[k]);
            }
            free(func->basicBlocks[j]->instructions);
            free(func->basicBlocks[j]);
        }
        free(func->basicBlocks);
        // 函数虚拟寄存器表
        for (int j = 0; j < func->virtRegsSize + 128; j++)
            { if (func->virtRegs[j] != NULL) free(func->virtRegs[j]); }
        free(func->virtRegs);
        // 函数序言和函数尾声
        for (int j = 0; j < func->funcHeadSize; j++)
            if (func->funcHead[j] != NULL) free(func->funcHead[j]);
        for (int j = 0; j < 8; j++) 
            if (func->funcTail[j] != NULL) free(func->funcTail[j]);
        free(func->funcHead);
        free(func->funcTail);

        free(func);
    }
    free(mipsMoudle->Text->mipsFuncs);
        
    // Text段物理寄存器表
    for (int i = $zero; i <= $ra; i++)
        free(mipsMoudle->Text->physRegs[i]);   
    free(mipsMoudle->Text);

    free(mipsMoudle);
}