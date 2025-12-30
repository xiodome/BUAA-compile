#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include"../global.h"

/*--------------GLOBAL--------------*/
AnalysisMoudle* analysisMoudle = NULL;

#define MAXDEFSIZE 2
#define MAXVARCOUNTSIZE 256

// 对 mergedBasicBlock 进行变量分析，便于后续完成寄存器分配
void initialAnalysisMoudle() {
    analysisMoudle = malloc(sizeof(AnalysisMoudle));

    analysisMoudle->analysisFuncsSize = midEndModule->midEndFunctionsSize;
    analysisMoudle->analysisFuncs = malloc(analysisMoudle->analysisFuncsSize * sizeof(AnalysisFunc*));
    for (int i = 0; i < midEndModule->midEndFunctionsSize; i++) {
        AnalysisFunc* anaFunc = malloc(sizeof(AnalysisFunc));

        anaFunc->analysisBlocksSize = midEndModule->midEndFunctions[i]->mergedBasicBlocksSize;
        anaFunc->analysisBlocks = malloc(anaFunc->analysisBlocksSize * sizeof(AnalysisBaiscBlock*));
        for (int j = 0; j < anaFunc->analysisBlocksSize; j++) {
            AnalysisBaiscBlock* anaBlock = malloc(sizeof(AnalysisBaiscBlock));

            anaBlock->instructionsSize = midEndModule->midEndFunctions[i]->mergedBasicBlocks[j]->instructionsSize;
            anaBlock->instructions = malloc((anaBlock->instructionsSize + 64) * sizeof(AnalysisInstruction*));
            for (int k = 0; k < anaBlock->instructionsSize; k++) {
                AnalysisInstruction* anaIns = malloc(sizeof(AnalysisInstruction));

                anaIns->DefSize = 0; anaIns->Def = malloc(MAXDEFSIZE * sizeof(int));
                anaIns->InSize = 0; anaIns->In = malloc(MAXVARCOUNTSIZE * sizeof(int));
                anaIns->OutSize = 0; anaIns->Out = malloc(MAXVARCOUNTSIZE * sizeof(int));
                anaIns->UseSize = 0; anaIns->Use = malloc(MAXVARCOUNTSIZE * sizeof(int));

                anaBlock->instructions[k] = anaIns;
            }
            anaBlock->DefSize = 0; anaBlock->Def = malloc(MAXVARCOUNTSIZE * sizeof(int));
            anaBlock->InSize = 0; anaBlock->In = malloc(MAXVARCOUNTSIZE * sizeof(int));
            anaBlock->OutSize = 0; anaBlock->Out = malloc(MAXVARCOUNTSIZE * sizeof(int));
            anaBlock->UseSize = 0; anaBlock->Use = malloc(MAXVARCOUNTSIZE * sizeof(int));

            anaFunc->analysisBlocks[j] = anaBlock;
        }

        analysisMoudle->analysisFuncs[i] = anaFunc;
    }
}


void freeAnalysisMoudle() {
    for (int i = 0; i < analysisMoudle->analysisFuncsSize; i++) {
        AnalysisFunc* func = analysisMoudle->analysisFuncs[i];
        for (int j = 0; j < func->analysisBlocksSize; j++) {
            AnalysisBaiscBlock* block = func->analysisBlocks[j];
            for (int k = 0; k < block->instructionsSize; k++) {
                free(block->instructions[k]->Def); free(block->instructions[k]->In);
                free(block->instructions[k]->Out); free(block->instructions[k]->Use);
                free(block->instructions[k]);
            }
            free(block->instructions);
            free(block->Def); free(block->In); free(block->Out); free(block->Use);
            free(block);
        }
        free(func);
    }
    free(analysisMoudle);
}


void manageUseAndDef() {    // 获取基本块和指令的 use 和 def
    for (int funcIdx = 0; funcIdx < midEndModule->midEndFunctionsSize; funcIdx++) {
        MidEndFunction* func = midEndModule->midEndFunctions[funcIdx];
        // 计算 use[B] 和 def[B]
        for (int blockIdx = 0; blockIdx < func->mergedBasicBlocksSize; blockIdx++) {
            AnalysisBaiscBlock* anaBlock = analysisMoudle->analysisFuncs[funcIdx]->analysisBlocks[blockIdx];
            MidEndBasicBlock* midBlock = func->mergedBasicBlocks[blockIdx];

            for (int i = 0; i < midBlock->instructionsSize; i++) {
                AnalysisInstruction* anaIns = anaBlock->instructions[i];
                Instruction* ins = midBlock->instructions[i];
                int start = 0;
                if ((ins->opCode >= LLVM__ADD && ins->opCode <= LLVM__GETELEMENTPTR && ins->opCode != LLVM__STORE) || ins->opCode == LLVM__ZEXT) {
                    // 均是有result的， 有def
                    start++;
                    if (ins->opCode != LLVM__CALL || ins->type_Type[0] != VOID) {
                        anaIns->Def[anaIns->DefSize++] = ins->value_Index[0];
                        int flag = 0; 
                        for (int j = 0; j < anaBlock->DefSize; j++) if (anaBlock->Def[j] == ins->value_Index[0]) {flag = 1; break;}
                        if (!flag) anaBlock->Def[anaBlock->DefSize++] = ins->value_Index[0];
                    }
                }

                for (; start < ins->valuesSize; start++) {  // 余下均为 use
                    if (ins->value_Source[start] != SOURCE_LOCAL) continue;     // 只处理虚拟寄存器
                    int flag1 = 0, flag2 = 0;
                    for (int j = 0; j < anaIns->UseSize; j++) if (anaIns->Use[j] == ins->value_Index[start]) {flag1 = 1; break;}
                    if (!flag1) anaIns->Use[anaIns->UseSize++] = ins->value_Index[start];
                    for (int j = 0; j < anaBlock->UseSize; j++) if (anaBlock->Use[j] == ins->value_Index[start]) {flag2 = 1; break;}
                    if (!flag2) anaBlock->Use[anaBlock->UseSize++] = ins->value_Index[start];
                }
                
                // 处理 phi 带来的 moves
                if (optimizationLevel_midend >= OPTIMIZATION_LEVEL_BASIC && i == midBlock->instructionsSize - 1 
                    && ins->opCode == LLVM__BR && ins->modifier != -1) {
                        int offset = ins->valuesSize, align = (offset == 1) ? 2 : 3;
                        for (int j = 0; j < ins->modifier; j++) {   
                            AnalysisInstruction* phiIns = malloc(sizeof(AnalysisInstruction));
                            phiIns->DefSize = 0; phiIns->Def = malloc(MAXDEFSIZE * sizeof(int));
                            phiIns->InSize = 0; phiIns->In = malloc(MAXVARCOUNTSIZE * sizeof(int));
                            phiIns->OutSize = 0; phiIns->Out = malloc(MAXVARCOUNTSIZE * sizeof(int));
                            phiIns->UseSize = 0; phiIns->Use = malloc(MAXVARCOUNTSIZE * sizeof(int));
                            anaBlock->instructions[anaBlock->instructionsSize++] = phiIns;

                            // DEF: dst
                            phiIns->Def[phiIns->DefSize++] = ins->value_Index[offset + align * j]; 
                            int flag = 0;
                            for (int k = 0; k < anaBlock->DefSize; k++) if (anaBlock->Def[k] == ins->value_Index[offset + align * j]) {flag = 1; break;}
                            if (!flag) anaBlock->Def[anaBlock->DefSize++] = ins->value_Index[0];
                            // USE:
                            if (ins->value_Source[1 + offset + align * j] != SOURCE_LOCAL) continue;
                            int flag1 = 0, flag2 = 0;
                            for (int k = 0; k < phiIns->UseSize; k++) if (phiIns->Use[k] == ins->value_Index[1 + offset + align * j]) {flag1 = 1; break;}
                            if (!flag1) phiIns->Use[phiIns->UseSize++] = ins->value_Index[1 + offset + align * j];
                            for (int k = 0; k < anaBlock->UseSize; k++) if (anaBlock->Use[k] == ins->value_Index[1 + offset + align * j]) {flag2 = 1; break;}
                            if (!flag2) anaBlock->Use[anaBlock->UseSize++] = ins->value_Index[1 + offset + align * j];
                        }
                    }
            }
        }
    }
    
}

void blockAnalysis(int funcIdx) {  // 基本块级活跃变量分析
    
}


void insAnalysis() {    // 指令级活跃变量分析

}


/* D:\\Workspace\\github\\BUAA-compile\\hw7_code_optimization\\Output\\ */
void fprintfVarAnalysis() {
    FILE* varAna = fopen("D:\\Workspace\\github\\BUAA-compile\\hw7_code_optimization\\Output\\varAna.txt", "w");

    for (int funcIdx = 0; funcIdx < analysisMoudle->analysisFuncsSize; funcIdx++) {
        fprintf(varAna, "=================func:%s=================\n", midEndModule->midEndFunctions[funcIdx]->functionName);
        AnalysisFunc* anaFunc = analysisMoudle->analysisFuncs[funcIdx];
        for (int blockIdx = 0; blockIdx < anaFunc->analysisBlocksSize; blockIdx++) {
            fprintf(varAna, "-----------------block%d-----------------\n", midEndModule->midEndFunctions[funcIdx]->mergedBasicBlocks[blockIdx]->labelNum);
            AnalysisBaiscBlock* anaBlock = anaFunc->analysisBlocks[blockIdx];

            fprintf(varAna, "\tDEF: { ");
            if (!anaBlock->DefSize) fprintf(varAna, "NONE");
            for (int i = 0; i < anaBlock->DefSize; i++) {
                fprintf(varAna, "%d", anaBlock->Def[i]);
                if (i != anaBlock->DefSize - 1) fprintf(varAna, ", ");
            }
            fprintf(varAna, " }\n");

            fprintf(varAna, "\tUSE: { ");
            if (!anaBlock->UseSize) fprintf(varAna, "NONE");
            for (int i = 0; i < anaBlock->UseSize; i++) {
                fprintf(varAna, "%d", anaBlock->Use[i]);
                if (i != anaBlock->UseSize - 1) fprintf(varAna, ", ");
            }
            fprintf(varAna, " }\n");

            fprintf(varAna, "\tIN: { ");
            if (!anaBlock->InSize) fprintf(varAna, "NONE");
            for (int i = 0; i < anaBlock->InSize; i++) {
                fprintf(varAna, "%d", anaBlock->In[i]);
                if (i != anaBlock->InSize - 1) fprintf(varAna, ", ");
            }
            fprintf(varAna, " }\n");

            fprintf(varAna, "\tOUT: { ");
            if (!anaBlock->OutSize) fprintf(varAna, "NONE");
            for (int i = 0; i < anaBlock->OutSize; i++) {
                fprintf(varAna, "%d", anaBlock->Out[i]);
                if (i != anaBlock->OutSize - 1) fprintf(varAna, ", ");
            }
            fprintf(varAna, " }\n\n");


            for (int i = 0; i < anaBlock->instructionsSize; i++) {  
                if (i >= midEndModule->midEndFunctions[funcIdx]->mergedBasicBlocks[blockIdx]->instructionsSize) // 到末尾的 moves
                    { fprintf(varAna, ">>>ins%d: moves<<<\n", i);}
                else fprintf(varAna, ">>>ins%d: %s<<<\n"
                    , i, instructionToString(midEndModule->midEndFunctions[funcIdx]->mergedBasicBlocks[blockIdx]->instructions[i]));
                AnalysisInstruction* anaIns = anaBlock->instructions[i];

                fprintf(varAna, "\t\tDEF: { "); 
                if (!anaIns->DefSize) fprintf(varAna, "NONE");
                for (int i = 0; i < anaIns->DefSize; i++) {
                    fprintf(varAna, "%d", anaIns->Def[i]);
                    if (i != anaIns->DefSize - 1) fprintf(varAna, ", ");
                }
                fprintf(varAna, " }\n");

                fprintf(varAna, "\t\tUSE: { ");
                if (!anaIns->UseSize) fprintf(varAna, "NONE");
                for (int i = 0; i < anaIns->UseSize; i++) {
                    fprintf(varAna, "%d", anaIns->Use[i]);
                    if (i != anaIns->UseSize - 1) fprintf(varAna, ", ");
                }
                fprintf(varAna, " }\n");

                fprintf(varAna, "\t\tIN: { ");
                if (!anaIns->InSize) fprintf(varAna, "NONE");
                for (int i = 0; i < anaIns->InSize; i++) {
                    fprintf(varAna, "%d", anaIns->In[i]);
                    if (i != anaIns->InSize - 1) fprintf(varAna, ", ");
                }
                fprintf(varAna, " }\n");

                fprintf(varAna, "\t\tOUT: { ");
                if (!anaIns->OutSize) fprintf(varAna, "NONE");
                for (int i = 0; i < anaIns->OutSize; i++) {
                    fprintf(varAna, "%d", anaIns->Out[i]);
                    if (i != anaIns->OutSize - 1) fprintf(varAna, ", ");
                }
                fprintf(varAna, " }\n\n");
            }
        }
        fprintf(varAna, "\n\n");
    }

    fclose(varAna);
}