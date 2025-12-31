#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include"../global.h"

/*--------------GLOBAL--------------*/
AnalysisMoudle* analysisMoudle = NULL;
int slotAllocaCount = 0;

#define MAXDEFSIZE 2
#define MAXVARCOUNTSIZE 256

// 对 mergedBasicBlock 进行变量分析，便于后续完成寄存器分配
void initialAnalysisMoudle() {
    analysisMoudle = malloc(sizeof(AnalysisMoudle));

    analysisMoudle->analysisFuncsSize = midEndModule->midEndFunctionsSize;
    analysisMoudle->analysisFuncs = malloc(analysisMoudle->analysisFuncsSize * sizeof(AnalysisFunc*));
    for (int i = 0; i < midEndModule->midEndFunctionsSize; i++) {
        initialAnalysisFunc(i);
    }
}


void initialAnalysisFunc(int FuncIdx) {
    AnalysisFunc* anaFunc = malloc(sizeof(AnalysisFunc));
    int i = FuncIdx;
    // 基本块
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

    // 冲突图
    anaFunc->conflictGraph = malloc(sizeof(ConflictGraph));
    anaFunc->conflictGraph->matrixSize = module->functions[midEndModule->midEndFunctions[i]->llvmFuncIdx]->functionAramIdx;
    anaFunc->conflictGraph->unColorsCount = 0;
    anaFunc->conflictGraph->colors = malloc(anaFunc->conflictGraph->matrixSize * sizeof(int));
    for (int i = 0; i < anaFunc->conflictGraph->matrixSize; i++) anaFunc->conflictGraph->colors[i] = -1; // 初始全都没有颜色
    anaFunc->conflictGraph->flags = calloc(anaFunc->conflictGraph->matrixSize, sizeof(int));
    for (int i = 0; i < anaFunc->conflictGraph->matrixSize; i++) anaFunc->conflictGraph->flags[i] = 1; // 初始全都在图中
    anaFunc->conflictGraph->matrix = malloc(anaFunc->conflictGraph->matrixSize * sizeof(int*));
    for (int k = 0; k < anaFunc->conflictGraph->matrixSize; k++)
        anaFunc->conflictGraph->matrix[k] = calloc(anaFunc->conflictGraph->matrixSize, sizeof(int));
    // 寄存器化简情况
    anaFunc->conflictGraph->allocaStack = malloc(anaFunc->conflictGraph->matrixSize * sizeof(int));
    anaFunc->conflictGraph->allocaTop = 0;
    anaFunc->conflictGraph->unAllocaStack = malloc(anaFunc->conflictGraph->matrixSize * sizeof(int));
    anaFunc->conflictGraph->unAllocaTop = 0;

    analysisMoudle->analysisFuncs[i] = anaFunc;
}

void freeAnalysisMoudle() {
    for (int i = 0; i < analysisMoudle->analysisFuncsSize; i++) {
        freeAnalysisFunc(i);
    }
    free(analysisMoudle);
}

void freeAnalysisFunc(int FuncIdx) {
    AnalysisFunc* func = analysisMoudle->analysisFuncs[FuncIdx];
    // 基本块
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
    // 冲突图
    for (int j = 0; j < func->conflictGraph->matrixSize; j++)
        free(func->conflictGraph->matrix[j]);
    free(func->conflictGraph->matrix);
    free(func->conflictGraph->colors);
    free(func->conflictGraph->flags);
    free(func->conflictGraph->allocaStack);
    free(func->conflictGraph->unAllocaStack);
    free(func->conflictGraph);

    free(func);
}


void manageUseAndDef(int funcIdx) {    // 获取基本块和指令的 use 和 def
    MidEndFunction* func = midEndModule->midEndFunctions[funcIdx];
    // 计算 use[B] 和 def[B]
    for (int blockIdx = 0; blockIdx < func->mergedBasicBlocksSize; blockIdx++) {
        if (optimizationLevel_midend >= OPTIMIZATION_LEVEL_BASIC && !midEndModule->CFGs[funcIdx]->CFGBasicBlocks[blockIdx]->reachable) continue;    // 不可达块不处理
        AnalysisBaiscBlock* anaBlock = analysisMoudle->analysisFuncs[funcIdx]->analysisBlocks[blockIdx];
        MidEndBasicBlock* midBlock = func->mergedBasicBlocks[blockIdx];

        for (int i = 0; i < midBlock->instructionsSize; i++) {
            AnalysisInstruction* anaIns = anaBlock->instructions[i];
            Instruction* ins = midBlock->instructions[i];
            int start = 0;
            if ((ins->opCode >= LLVM__ADD && ins->opCode <= LLVM__GETELEMENTPTR && ins->opCode != LLVM__STORE) || ins->opCode == LLVM__ZEXT) {
                // 均是有result的， 有def
                start++;
                if (ins->opCode != LLVM__CALL || ins->type_Type[0] != LLVM__VOID) {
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
                        if (!flag) anaBlock->Def[anaBlock->DefSize++] = ins->value_Index[offset + align * j];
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

void blockAnalysis(int funcIdx) {  // 基本块级活跃变量分析
    AnalysisFunc* anaFunc = analysisMoudle->analysisFuncs[funcIdx];
    int change = 1;
    while (change) {    // 从末尾向前分析
        change = 0;
        for (int blockIdx = anaFunc->analysisBlocksSize - 1; blockIdx >= 0; blockIdx--) {
            MidEndBasicBlock* midBlock = midEndModule->midEndFunctions[funcIdx]->mergedBasicBlocks[blockIdx];
            if (optimizationLevel_midend >= OPTIMIZATION_LEVEL_BASIC && !midEndModule->CFGs[funcIdx]->CFGBasicBlocks[blockIdx]->reachable) continue;    // 不可达的块不处理
            AnalysisBaiscBlock* anaBlock = anaFunc->analysisBlocks[blockIdx]; 
            // out = succs in 的并
            for (int idx = 0; idx < 2 && midBlock->nextBlockIdxs[idx] >= 0; idx++) {
                AnalysisBaiscBlock* succBlock = anaFunc->analysisBlocks[midBlock->nextBlockIdxs[idx]];
                for (int i = 0; i < succBlock->InSize; i++) {
                    int flag = 0;
                    for (int j = 0; j < anaBlock->OutSize; j++) if (anaBlock->Out[j] == succBlock->In[i]) {flag = 1; break;}
                    if (!flag) { anaBlock->Out[anaBlock->OutSize++] = succBlock->In[i]; change = 1;}
                }
            }
            // in = use 并 (out - def)
            int diff[256], diffSize = 0; // 计算 (out - def)
            for (int i = 0; i < anaBlock->OutSize; i++) {
                int flag1 = 0, flag2 = 0;
                for (int j = 0; j < anaBlock->DefSize; j++) if (anaBlock->Out[i] == anaBlock->Def[j]) {flag1 = 1; break;}
                if (flag1) continue; // 不属于 (out - def)
                for (int j = 0; j < diffSize; j++) if (anaBlock->Out[i] == diff[j]) {flag2 = 1; break;}
                if (!flag2) diff[diffSize++] = anaBlock->Out[i];    // 加入diff
            }
            for (int i = 0; i < anaBlock->UseSize; i++) {   // 把 use 加入 in
                int flag = 0;
                for (int j = 0; j < anaBlock->InSize; j++) if (anaBlock->Use[i] == anaBlock->In[j]) {flag = 1; break;}
                if (!flag) { anaBlock->In[anaBlock->InSize++] = anaBlock->Use[i]; change = 1;}
            }
            for (int i = 0; i < diffSize; i++) {    // 把 (out - def) 加入 in
                int flag = 0;
                for (int j = 0; j < anaBlock->InSize; j++) if (diff[i] == anaBlock->In[j]) {flag = 1; break;}
                if (!flag) { anaBlock->In[anaBlock->InSize++] = diff[i]; change = 1;}
            }
        }
    }
}


void insAnalysis(int funcIdx, int BlockIdx) {    // 指令级活跃变量分析
    if (optimizationLevel_midend >= OPTIMIZATION_LEVEL_BASIC && !midEndModule->CFGs[funcIdx]->CFGBasicBlocks[BlockIdx]->reachable) return;  // 不可达块跳过
    AnalysisBaiscBlock* anaBlock = analysisMoudle->analysisFuncs[funcIdx]->analysisBlocks[BlockIdx];
    for (int i = anaBlock->instructionsSize - 1; i >= 0; i--) { // 一遍处理可完成
        AnalysisInstruction* anaIns = anaBlock->instructions[i];
        // out
        if (i == anaBlock->instructionsSize - 1) {  // 单独处理最后一条的 out = 基本块的 out
            for (int j = 0; j < anaBlock->OutSize; j++) {
                int flag = 0;
                for (int k = 0; k < anaIns->OutSize; k++) if (anaIns->Out[k] == anaBlock->Out[j]) {flag = 1; break;}
                if (!flag) anaIns->Out[anaIns->OutSize++] = anaBlock->Out[j];
            }
        } else {    // 其他的 out = 后一条指令的 in
            AnalysisInstruction* succIns = anaBlock->instructions[i + 1];
            for (int j = 0; j < succIns->InSize; j++) {
                int flag = 0;
                for (int k = 0; k < anaIns->OutSize; k++) if (anaIns->Out[k] == succIns->In[j]) {flag = 1; break;}
                if (!flag) anaIns->Out[anaIns->OutSize++] = succIns->In[j];
            }
        }
        // in = use 并 (out - def)
        int diff[256], diffSize = 0; // 计算 (out - def)
        for (int i = 0; i < anaIns->OutSize; i++) {
            int flag1 = 0, flag2 = 0;
            for (int j = 0; j < anaIns->DefSize; j++) if (anaIns->Out[i] == anaIns->Def[j]) {flag1 = 1; break;}
            if (flag1) continue; // 不属于 (out - def)
            for (int j = 0; j < diffSize; j++) if (anaIns->Out[i] == diff[j]) {flag2 = 1; break;}
            if (!flag2) diff[diffSize++] = anaIns->Out[i];    // 加入diff
        }
        for (int i = 0; i < anaIns->UseSize; i++) {   // 把 use 加入 in
            int flag = 0;
            for (int j = 0; j < anaIns->InSize; j++) if (anaIns->Use[i] == anaIns->In[j]) {flag = 1; break;}
            if (!flag) anaIns->In[anaIns->InSize++] = anaIns->Use[i];
        }
        for (int i = 0; i < diffSize; i++) {    // 把 (out - def) 加入 in
            int flag = 0;
            for (int j = 0; j < anaIns->InSize; j++) if (diff[i] == anaIns->In[j]) {flag = 1; break;}
            if (!flag) anaIns->In[anaIns->InSize++] = diff[i];
        }
    }
}


void getConflictGraph(int FuncIdx) {
    AnalysisFunc* func = analysisMoudle->analysisFuncs[FuncIdx];
    ConflictGraph* G = func->conflictGraph;
    for (int blockIdx = 0; blockIdx < func->analysisBlocksSize; blockIdx++) { 
        AnalysisBaiscBlock* block = func->analysisBlocks[blockIdx];
        for (int i = 0; i < block->instructionsSize; i++) {
            AnalysisInstruction* ins = block->instructions[i];
            if (!ins->DefSize) continue;
            int def = ins->Def[0]; 
            for (int j = 0; j < ins->OutSize; j++) { // 加边
                if (def == ins->Out[j]) continue;   // 不要自圈
                //G->flags[def] = 1; G->flags[ins->Out[j]] = 1; 
                G->matrix[def][ins->Out[j]] = 1;
                G->matrix[ins->Out[j]][def] = 1;
            }
        }
    }
}


void simplifyConflictGraph(int FuncIdx) { 
    AnalysisFunc* func = analysisMoudle->analysisFuncs[FuncIdx];
    ConflictGraph* G = func->conflictGraph;
    int leftCount = 0;
    for (int i = 0; i < G->matrixSize; i++) if (G->flags[i]) leftCount++;
    int copyMatrix[G->matrixSize][G->matrixSize], edgesCount[G->matrixSize];
    for (int i = 0; i < G->matrixSize; i++) {
        edgesCount[i] = 0;
        for (int j = 0; j < G->matrixSize; j++) {
            copyMatrix[i][j] = G->matrix[i][j];
            if (copyMatrix[i][j]) edgesCount[i]++;
        }   
    }
    
    while(leftCount) {  // 不断化简 (一次删一个)
        int flag = 0; // 是否有边数足够小的可以化简的
        int min = G->matrixSize + 1, minIdx= -1;
        for (int i = 0; i < G->matrixSize; i++) { // 找最小的删除
            if (G->flags[i] && edgesCount[i] < min) 
                { min = edgesCount[i]; minIdx = i; }
        }
        if (min >= FREEREGSIZE) flag = 1;   // 最小边也大于 K

        if (!flag) { // 图中剩余且边数够小 
            G->allocaStack[G->allocaTop++] = minIdx; // 入栈
            G->flags[minIdx] = 0;
            for(int j = 0; j < G->matrixSize; j++) {
                if (copyMatrix[minIdx][j]) edgesCount[j]--; // 减边
                copyMatrix[j][minIdx] = 0; copyMatrix[minIdx][j] = 0;
            }
            leftCount--;
        } else {    // 所有边数都不够小
            int max = -1, maxIdx = -1;
            for (int i = 0; i < G->matrixSize; i++) { // 找到还在图里的最大的删去
                if (G->flags[i] && edgesCount[i] > max) 
                    { max = edgesCount[i]; maxIdx = i; }
            } 
            G->unAllocaStack[G->unAllocaTop++] = maxIdx; 
            G->flags[maxIdx] = 0;  
            for(int j = 0; j < G->matrixSize; j++) {  
                if (copyMatrix[maxIdx][j]) edgesCount[j]--; // 减边
                copyMatrix[j][maxIdx] = 0; copyMatrix[maxIdx][j] = 0; 
            } 
            leftCount--;
        } 
    }
}


void paintReg(int FuncIdx) {
    AnalysisFunc* func = analysisMoudle->analysisFuncs[FuncIdx];
    ConflictGraph* G = func->conflictGraph;
    int unPaintCount = 0;
    // 先处理 allocaStack
    for (int i = G->allocaTop - 1; i >= 0; i--) {
        int usedColors[FREEREGSIZE]; // 用哈希
        for (int j = 0; j < FREEREGSIZE; j++) usedColors[j] = 0;
        for (int j = 0; j < G->matrixSize; j++) // 获取使用了的颜色
            if (G->matrix[G->allocaStack[i]][j] && G->colors[j] != -1) usedColors[G->colors[j]] = 1; 
        int color = -1; // 找颜色
        for (int j = 0; j < FREEREGSIZE; j++) if (usedColors[j] == 0) {color = j; break;}
        if (color == -1) unPaintCount++; //printf("no free color for alloca:%d\n", G->allocaStack[i]);
        else G->colors[G->allocaStack[i]] = color; // 填色
    }
    // 处理 unAllocaStack
    for (int i = G->unAllocaTop - 1; i >= 0; i--) {
        int usedColors[FREEREGSIZE]; // 用哈希
        for (int j = 0; j < FREEREGSIZE; j++) usedColors[j] = 0;
        for (int j = 0; j < G->matrixSize; j++) // 获取使用了的颜色
            if (G->matrix[G->unAllocaStack[i]][j] && G->colors[j] != -1) usedColors[G->colors[j]] = 1; 
        int color = -1; // 找颜色
        for (int j = 0; j < FREEREGSIZE; j++) if (usedColors[j] == 0) {color = j; break;}
        if (color == -1) unPaintCount++; //printf("no free color for unAlloca:%d\n", G->unAllocaStack[i]);
        else G->colors[G->unAllocaStack[i]] = color; // 填色
    }
    printf("funcIdx:%d unPaintCount:%d\n", FuncIdx, unPaintCount);
    G->unColorsCount = unPaintCount;
}


void rewriteIR(int FuncIdx) {
    AnalysisFunc* func = analysisMoudle->analysisFuncs[FuncIdx];
    ConflictGraph* G = func->conflictGraph;

    // 找出所有 spill 变量
    int spillIds[5][G->matrixSize], spillIdsSize = 0; // 0:原 1:alloca新 2:load用 3:store用
    for (int i = 0; i < G->matrixSize; i++) 
        if (G->colors[i] == -1) 
            spillIds[0][spillIdsSize++] = i;

    if (spillIdsSize == 0) return; // 没有 spill 直接返回

    for (int i = 0; i < spillIdsSize; i++)  // 初始化 load store
        {spillIds[2][i] = -1; spillIds[3][i] = -1; spillIds[4][i] = 0;}
        // 4 记录上一次是 load(1) 还是 store(0)

    int aramsIdx = module->functions[midEndModule->midEndFunctions[FuncIdx]->llvmFuncIdx]->functionAramIdx;

    // 为每个 spill 分配 alloca
    Instruction* allocaIns[spillIdsSize];
    for (int i = 0; i < spillIdsSize; i++) {
        spillIds[1][i] = aramsIdx;
        TV.type_Type[0] = LLVM__I32; TV.type_Size[0] = 1;
        TV.value_Source[0] = SOURCE_LOCAL; TV.value_Index[0] = aramsIdx++;
        Instruction* ins = newInstrution(LLVM__ALLOCA, INS_FIRST_FORM, 1, 1, INS_NO_COND, INS_NO_MODIFIER, NULL);
        allocaIns[i] = ins;
    }

    
    // 遍历一遍源程序
    for (int b = 0; b < midEndModule->midEndFunctions[FuncIdx]->mergedBasicBlocksSize; b++) {
        MidEndBasicBlock* midBlock = midEndModule->midEndFunctions[FuncIdx]->mergedBasicBlocks[b];
        Instruction* temps[midBlock->instructionsSize * 5];
        int tempsSize = 0;

        if (b == 0) for (int i = 0; i < spillIdsSize; i++) temps[tempsSize++] = allocaIns[i]; // 把新加的alloca加入

        for (int i = 0; i < midBlock->instructionsSize; i++) {
            Instruction* ins = midBlock->instructions[i];
            AnalysisInstruction* anaIns = analysisMoudle->analysisFuncs[FuncIdx]->analysisBlocks[b]->instructions[i];

            // 先看 use
            for (int j = 0; j < anaIns->UseSize; j++) { // 如果 use
                int useId = anaIns->Use[j], spillId = -1, spIdx = -1;
                for (int k = 0; k < spillIdsSize; k++) if (spillIds[0][k] == useId) {spIdx = k; break;}
                if (spIdx == -1) continue; // 不是 spill
                // 先插入 load
                spillId = spillIds[1][spIdx];
                if (spillIds[2][spIdx] == -1) spillIds[2][spIdx] = aramsIdx++;
                int loadTmp = spillIds[2][spIdx];
                if(spillIds[4][spIdx] == 0) {   // 上一次是store才需要load
                    spillIds[4][spIdx] = 1;
                    TV.type_Type[0] = TV.type_Type[1] = LLVM__I32;
                    TV.type_Size[0] = TV.type_Size[1] = 1;
                    TV.value_Source[0] = TV.value_Source[1] = SOURCE_LOCAL;
                    TV.value_Index[0] = loadTmp;      // 目标寄存器
                    TV.value_Index[1] = spillId;    // 源 spill slot
                    Instruction* loadIns = newInstrution(LLVM__LOAD, INS_FIRST_FORM, 2, 2, INS_NO_COND, INS_NO_MODIFIER, NULL);
                    temps[tempsSize++] = loadIns;
                }
                // 替换所有 use 操作数为 loadTmp
                int v = (anaIns->DefSize || (ins->opCode == LLVM__CALL && ins->type_Type[0] == LLVM__VOID))? 1 : 0;
                for (; v < ins->valuesSize; v++)
                    if (ins->value_Source[v] == SOURCE_LOCAL && ins->value_Index[v] == useId)
                        ins->value_Index[v] = loadTmp;
            }
            // 插入原指令 
            temps[tempsSize++] = ins;
            // 再看 def
            for (int j = 0; j < anaIns->DefSize; j++) { // 如果 def
                int defId = anaIns->Def[j], spillId = -1, spIdx = -1;
                for (int k = 0; k < spillIdsSize; k++) if (spillIds[0][k] == defId) {spIdx = k; break;}
                if (spIdx == -1) continue; // 不是 spill
                spillId = spillIds[1][spIdx];
                if (spillIds[3][spIdx] == -1) spillIds[3][spIdx] = aramsIdx++;
                int defTmp = spillIds[3][spIdx];
                ins->value_Index[0] = defTmp;
                // 后插入 store
                spillIds[4][spIdx] = 0;
                TV.type_Type[0] = TV.type_Type[1] = LLVM__I32;
                TV.type_Size[0] = TV.type_Size[1] = 1;
                TV.value_Source[0] = TV.value_Source[1] = SOURCE_LOCAL;
                TV.value_Index[0] = defTmp;     // 源寄存器
                TV.value_Index[1] = spillId;  // 目标 spill slot
                Instruction* storeIns = newInstrution(LLVM__STORE, INS_FIRST_FORM, 2, 2, INS_NO_COND, INS_NO_MODIFIER, NULL);
                temps[tempsSize++] = storeIns;
            }
        }
        
        // 回填
        if (midBlock->instructionsSize < tempsSize) {
            midBlock->instructionsCapacity = tempsSize + 32;
            midBlock->instructions = realloc(midBlock->instructions, midBlock->instructionsCapacity * sizeof(Instruction*));
        }
        for (int i = 0; i < tempsSize; i++) {
            midBlock->instructions[i] = temps[i];
            //printf("%s\n", instructionToString(temps[i]));
        }
        midBlock->instructionsSize = tempsSize;
    }

    module->functions[midEndModule->midEndFunctions[FuncIdx]->llvmFuncIdx]->functionAramIdx = aramsIdx;
}



/* D:\\Workspace\\github\\BUAA-compile\\hw7_code_optimization\\Output\\ */
void fprintfVarAnalysis() {
    FILE* varAna = fopen("D:\\Workspace\\github\\BUAA-compile\\hw7_code_optimization\\Output\\varAna.txt", "w");

    for (int funcIdx = 0; funcIdx < analysisMoudle->analysisFuncsSize; funcIdx++) {
        fprintf(varAna, "=================func:%s=================\n", midEndModule->midEndFunctions[funcIdx]->functionName);
        AnalysisFunc* anaFunc = analysisMoudle->analysisFuncs[funcIdx];
        
        // 冲突图
        fprintf(varAna, "conflictGraphFlags:\n");
        for (int i = 0; i < anaFunc->conflictGraph->matrixSize; i++) fprintf(varAna, "%d ", anaFunc->conflictGraph->flags[i]);
        fprintf(varAna, "\nconflictGraph:\n");
        for (int i = 0; i < anaFunc->conflictGraph->matrixSize; i++) {
            for (int j = 0; j <= i; j++) fprintf(varAna, "%d ", anaFunc->conflictGraph->matrix[i][j]);// 只要一半就行 
                fprintf(varAna, "\n");
        }
        fprintf(varAna, "\nalloacStack:\n");
        for (int i = 0; i < anaFunc->conflictGraph->allocaTop; i++) fprintf(varAna, "%d ", anaFunc->conflictGraph->allocaStack[i]);
        fprintf(varAna, "\nunAlloacStack:\n");
        for (int i = 0; i < anaFunc->conflictGraph->unAllocaTop; i++) fprintf(varAna, "%d ", anaFunc->conflictGraph->unAllocaStack[i]);
        fprintf(varAna, "\npaintReslut:\n");
        for (int i = 0; i < FREEREGSIZE; i++) {
            fprintf(varAna, "alloca %d regs:", i);
            for (int j = 0; j < anaFunc->conflictGraph->matrixSize; j++) if (anaFunc->conflictGraph->colors[j] == i) fprintf(varAna, " %d", j);
            fprintf(varAna, "\n");
        }
        fprintf(varAna, "\nunAlloca regs:");
        for (int i = 0; i < anaFunc->conflictGraph->matrixSize; i++) if (anaFunc->conflictGraph->colors[i] == -1) fprintf(varAna, " %d", i);
        fprintf(varAna, "\n\n\n");
        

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