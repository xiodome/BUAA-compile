#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include"../global.h"

void initialCFGs() {
    midEndModule->CFGs = malloc(midEndModule->midEndFunctionsSize * sizeof(CFG*));

    for (int i = 0 ; i < midEndModule->midEndFunctionsSize; i++) {
        MidEndFunction* func = midEndModule->midEndFunctions[i];
        CFG* cfg = malloc(sizeof(CFG));
        cfg->CFGsize = func->mergedBasicBlocksSize;
        cfg->CFGBasicBlocks = malloc(cfg->CFGsize * sizeof(CFGBasicBlock*));
        cfg->preds = malloc(cfg->CFGsize * sizeof(int*));
        cfg->predsColSize = malloc(cfg->CFGsize * sizeof(int));
        cfg->succs = malloc(cfg->CFGsize * sizeof(int*));
        cfg->succsColSize = malloc(cfg->CFGsize * sizeof(int));
        cfg->vars = NULL;
        cfg->varsSize = 0;

        for (int j = 0; j < cfg->CFGsize; j++) {
            MidEndBasicBlock* midBlock = func->mergedBasicBlocks[j];
            CFGBasicBlock* block = malloc(sizeof(CFGBasicBlock));
            block->id = j;
            block->reachable = 0;
            // 初始化支配块信息
            // Dom(Entry) = {Entry}; Dom(B) = 所有基本块 (B ≠ entry)
            block->domsSize = j ? cfg->CFGsize : 1; // 0 为 entry 块
            block->doms = calloc(cfg->CFGsize, sizeof(int));
            for (int k = 0; k < block->domsSize; k++)
                block->doms[k] = 1; // 用哈希表
            // 直接支配
            block->immDom = -1;
            // 支配树
            block->DomTreeChildren = calloc(cfg->CFGsize, sizeof(int)); // 也用哈希 
            block->DomTreeChildCount = 0;
            // 支配边界
            block->DF = calloc(cfg->CFGsize, sizeof(int)); // 也用哈希 
            block->DFSize = 0;
            // Def
            block->Defs = NULL;
            block->DefsSize = 0;
            // phi 指令
            block->phiInses = NULL;
            block->phiInsSize = 0;

            cfg->CFGBasicBlocks[j] = block;


            // 基本块前驱节点
            cfg->predsColSize[j] = midBlock->lastBlockSize;
            if (cfg->predsColSize[j]) {
                cfg->preds[j] = malloc(cfg->predsColSize[j] * sizeof(int));
                for (int k = 0; k < cfg->predsColSize[j]; k++) 
                    cfg->preds[j][k] = midBlock->lastBlockIdxs[k];
            } else cfg->preds[j] = NULL;
            
            // 基本块后继节点
            cfg->succsColSize[j] = (midBlock->nextBlockIdxs[0] == -1 && midBlock->nextBlockIdxs[1] == -1) ? 0 : 
                                   (midBlock->nextBlockIdxs[0] != -1 && midBlock->nextBlockIdxs[1] == -1) ? 1 :
                                   (midBlock->nextBlockIdxs[0] != -1 && midBlock->nextBlockIdxs[1] != -1) ? 2 : -1;
            if (cfg->succsColSize[j]) {
                cfg->succs[j] = malloc(cfg->succsColSize[j] * sizeof(int));
                for (int k = 0; k < cfg->succsColSize[j]; k++)
                    cfg->succs[j][k] = midBlock->nextBlockIdxs[k];
            } else cfg->succs[j] = NULL;
        }

        midEndModule->CFGs[i] = cfg;
    }
}


void dfsReachable(int CFGIdx, int BlockId) { // DFS 处理可达性
    CFG* cfg = midEndModule->CFGs[CFGIdx];
    CFGBasicBlock* block = cfg->CFGBasicBlocks[BlockId];
    if (block->reachable)
        return;

    block->reachable = 1;

    for (int i = 0; i < cfg->succsColSize[BlockId]; i++) {
        int succsId = cfg->succs[BlockId][i];
        dfsReachable(CFGIdx, succsId);
    }
}


void getDoms() { // 获取每个基本块的支配块
    CFG** cfgs = midEndModule->CFGs;
    for (int i = 0; i < midEndModule->midEndFunctionsSize; i++) {
        int change = 1;
        // dom(B) = {B} ⋃ ( ⋂ Dom(P) ), P ∈ pred(B) 其中 P 必须可达
        while (change) {
            change = 0;
            for (int j = 1; j < cfgs[i]->CFGsize; j++) { // entry 不会变
                int after[cfgs[i]->CFGsize], afterSize = 0;
                // ⋂ Dom(P)
                for (int k = 0; k < cfgs[i]->CFGsize; k++) { // 遍历所有基本块
                    int in = 1;
                    for (int l = 0; l < cfgs[i]->predsColSize[j]; l++) { // 遍历所有前驱
                        int id = cfgs[i]->preds[j][l];
                        if (!cfgs[i]->CFGBasicBlocks[id]->reachable) continue; // 不可达不用处理
                        if (!cfgs[i]->CFGBasicBlocks[id]->doms[k]) {in = 0; break;}
                    }
                    if (!cfgs[i]->predsColSize[j]) in = 0;
                    if (in) {after[k] = 1; afterSize++;}
                    else after[k] = 0;
                }
                if (!after[j]) {after[j] = 1; afterSize++;} // {B}

                // 回填
                if (cfgs[i]->CFGBasicBlocks[j]->domsSize != afterSize) change = 1;
                cfgs[i]->CFGBasicBlocks[j]->domsSize = afterSize;
                for (int k = 0; k < cfgs[i]->CFGsize; k++) { 
                    if (cfgs[i]->CFGBasicBlocks[j]->doms[k] != after[k]) change = 1;
                    cfgs[i]->CFGBasicBlocks[j]->doms[k] = after[k];
                }
            }
        }
    }
}

void getImmDoms() { // 获取基本块的直接支配者
    for (int i = 0; i < midEndModule->midEndFunctionsSize; i++) {
        CFG* cfg = midEndModule->CFGs[i];
        for (int j = 0; j < cfg->CFGsize; j++) {
            CFGBasicBlock* Block = cfg->CFGBasicBlocks[j];
            if (Block->domsSize == 1) // 只有一个支配无直接支配
                {Block->immDom = -1; continue;}

            for (int k = 0; k < cfg->CFGsize; k++) { // 遍历所有支配
                if (!Block->doms[k]) continue;
                if (k == j) continue;

                int ok = 1;
                for (int l = 0; l < cfg->CFGsize; l++) { // 遍历余下的所有支配
                    if (!Block->doms[l] || l == k || l == j) continue;
                    if (cfg->CFGBasicBlocks[l]->doms[k]) 
                        {ok = 0; break;}    // 若该支配同样支配k，则不是直接支配
                }

                if (ok) {Block->immDom = k; break;}
            }
        }
    }
}


void getDomTree() {
    for (int i = 0; i < midEndModule->midEndFunctionsSize; i++) {
        for (int j = 0 ; j < midEndModule->CFGs[i]->CFGsize; j++) {
            int immDom = midEndModule->CFGs[i]->CFGBasicBlocks[j]->immDom;
            if (immDom == -1) continue;
            midEndModule->CFGs[i]->CFGBasicBlocks[immDom]->DomTreeChildren[j] = 1;
            midEndModule->CFGs[i]->CFGBasicBlocks[immDom]->DomTreeChildCount++;
        }
    }
}

void getDF() {
    for (int i = 0; i < midEndModule->midEndFunctionsSize; i++) {
        CFG* cfg = midEndModule->CFGs[i];
        for (int j = 0; j < cfg->CFGsize; j++) {
            if (!cfg->CFGBasicBlocks[j]->reachable) continue;
            for (int k = 0; k < cfg->succsColSize[j]; k++) {
                int x = j, b = cfg->succs[j][k];
                while (x == b || !cfg->CFGBasicBlocks[b]->doms[x]) { // x 不严格支配 b
                    CFGBasicBlock* block = cfg->CFGBasicBlocks[x];
                    if (!block->DF[b]) {block->DF[b] = 1; block->DFSize++;}
                    x = block->immDom;
                }
            }
        }
    }
}



void getVarsAndDefs() {
    for (int i = 0; i < midEndModule->midEndFunctionsSize; i++) {
        CFG* cfg = midEndModule->CFGs[i];
        MidEndFunction* func = midEndModule->midEndFunctions[i];
        int var[2][module->functions[func->llvmFuncIdx]->functionAramsSize + 10];
        int varSize = 0;

        for (int j = 0; j < func->mergedBasicBlocksSize; j++) {
            int varDef[module->functions[func->llvmFuncIdx]->functionAramsSize + 10];
            int varDefSize = 0;
            for (int k = 0; k < func->mergedBasicBlocks[j]->instructionsSize; k++) {
                Instruction* instruction = func->mergedBasicBlocks[j]->instructions[k];
                if (instruction->opCode == LLVM__ALLOCA) {
                    var[0][varSize] = instruction->value_Index[0];
                    var[1][varSize++] = instruction->type_Type[0];
                }
                if (instruction->opCode == LLVM__STORE) {
                    int varIdx = instruction->value_Index[1];
                    int in = 0; // 先判断这个是不是alloca出来的
                    for (int l = 0; l < varSize; l++)
                        if (var[0][l] == varIdx) {in = 1; break;}
                    if (!in) continue;

                    int flag = 0;
                    for (int l = 0; l < varDefSize; l++)
                        if (varDef[l] == varIdx) {flag = 1; break;}
                    if (!flag) varDef[varDefSize++] = instruction->value_Index[1];
                }
            }

            cfg->CFGBasicBlocks[j]->DefsSize = varDefSize;
            if (varDefSize) cfg->CFGBasicBlocks[j]->Defs = malloc(varDefSize * sizeof(int));
            for (int k = 0; k < varDefSize; k++)
                cfg->CFGBasicBlocks[j]->Defs[k] = varDef[k];
        }

        cfg->varsSize = varSize;
        if (varSize) cfg->vars = malloc(cfg->varsSize * sizeof(CFGVar*));
        for (int j = 0; j < cfg->varsSize; j++) {
            CFGVar* cfgvar = malloc(sizeof(CFGVar));
            cfgvar->VarNum = var[0][j];
            cfgvar->VarType = var[1][j];
            cfgvar->DefBlocks = malloc(cfg->CFGsize * sizeof(int));
            cfgvar->DefBlocksSize = 0;

            cfg->vars[j] = cfgvar;
        }
         
        for (int j = 0; j < cfg->CFGsize; j++) {
            CFGBasicBlock* block = cfg->CFGBasicBlocks[j];
            for (int k = 0; k < block->DefsSize; k++) {
                CFGVar* cfgvar = NULL;
                for (int l = 0; l < cfg->varsSize; l++)
                    if (cfg->vars[l]->VarNum == block->Defs[k]) 
                        {cfgvar = cfg->vars[l]; break;}

                if (cfgvar) cfgvar->DefBlocks[cfgvar->DefBlocksSize++] = j;
            }

            block->phiInses = malloc(varSize * sizeof(phiIns*));
        }
    }
}


void getPhis() {
    for (int i = 0; i < midEndModule->midEndFunctionsSize; i++) {
        CFG* cfg = midEndModule->CFGs[i];
        for (int j = 0; j < cfg->varsSize; j++) {
            CFGVar* var = cfg->vars[j];
            var->PhiBlocks = malloc(cfg->CFGsize * sizeof(int));
            var->PhiBlocksSize = 0;
            if (!var->DefBlocksSize) continue;

            int W[cfg->CFGsize], F[cfg->CFGsize];   // F 为应该为该变量插入 phi 的基本块集合
            int Wsize = var->DefBlocksSize, Fsize = 0;
            for (int k = 0; k < Wsize; k++) // 初始化 W
                W[k] = var->DefBlocks[k];

            while (Wsize) {
                int X = W[Wsize - 1]; Wsize--;   // pop
                CFGBasicBlock* blockX = cfg->CFGBasicBlocks[X];
                for (int k = 0; k < cfg->CFGsize; k++) {  // DF 是哈希
                    if (!blockX->DF[k]) continue;
                    int Y = k, in = 0; // Y 是否属于 F
                    for (int l = 0; l < Fsize; l++) if (F[l] == Y) {in = 1; break;} 
                    if (in) continue;
                    F[Fsize++] = Y; // 应该在基本块 Y 插入 phi

                    in = 0; // Y 是否属于 W
                    for (int l = 0; l < Wsize; l++) if (W[l] == Y) {in = 1; break;} 
                    if (in) continue;
                    W[Wsize++] = Y;
                }
            }

            var->PhiBlocksSize = Fsize;
            for (int k = 0; k < Fsize; k++) // 填入
                var->PhiBlocks[k] = F[k];
        }
    }
}

void InsertPhiIns() {
    for (int i = 0; i < midEndModule->midEndFunctionsSize; i++) {
        CFG* cfg = midEndModule->CFGs[i];
        for (int j = 0; j < cfg->varsSize; j++) {
            CFGVar* var = cfg->vars[j];
            if (!var->PhiBlocksSize) continue;
            for (int k = 0; k < var->PhiBlocksSize; k++) {
                CFGBasicBlock* block = cfg->CFGBasicBlocks[var->PhiBlocks[k]];
                int predsSize = cfg->predsColSize[var->PhiBlocks[k]];

                phiIns* phi = malloc(sizeof(phiIns));
                phi->varNum = var->VarNum;
                phi->varType = var->VarType;
                phi->predsSize = 0; // 之后才能确定
                phi->predVals = malloc(predsSize * sizeof(int));
                phi->predLabels = malloc(predsSize * sizeof(int));

                block->phiInses[block->phiInsSize++] = phi;
            }
        }
    }
}



void freeCFGs() {
    for (int i = 0; i < midEndModule->midEndFunctionsSize; i++) {
        for (int j = 0; j < midEndModule->CFGs[i]->CFGsize; j++) {
            for (int k = 0; k < midEndModule->CFGs[i]->CFGBasicBlocks[j]->phiInsSize; k++) {
                free(midEndModule->CFGs[i]->CFGBasicBlocks[j]->phiInses[k]->predLabels);
                free(midEndModule->CFGs[i]->CFGBasicBlocks[j]->phiInses[k]->predVals);
                free(midEndModule->CFGs[i]->CFGBasicBlocks[j]->phiInses[k]);
            }
            if (midEndModule->CFGs[i]->CFGBasicBlocks[j]->phiInses)
                free(midEndModule->CFGs[i]->CFGBasicBlocks[j]->phiInses);
            if (midEndModule->CFGs[i]->CFGBasicBlocks[j]->Defs) 
                free(midEndModule->CFGs[i]->CFGBasicBlocks[j]->Defs);
            free(midEndModule->CFGs[i]->CFGBasicBlocks[j]->DF);
            free(midEndModule->CFGs[i]->CFGBasicBlocks[j]);
            free(midEndModule->CFGs[i]->preds[j]);
            free(midEndModule->CFGs[i]->succs[j]);
        }
        free(midEndModule->CFGs[i]->CFGBasicBlocks);
        free(midEndModule->CFGs[i]->preds);
        free(midEndModule->CFGs[i]->predsColSize);
        free(midEndModule->CFGs[i]->succs);
        free(midEndModule->CFGs[i]->succsColSize);
        if (midEndModule->CFGs[i]->vars) {
            for (int j = 0; j < midEndModule->CFGs[i]->varsSize; j++) {
                free(midEndModule->CFGs[i]->vars[j]->PhiBlocks);
                free(midEndModule->CFGs[i]->vars[j]->DefBlocks);
                free(midEndModule->CFGs[i]->vars[j]);
            }
            free(midEndModule->CFGs[i]->vars);
        }
            
    }
    free(midEndModule->CFGs);
}


void fprintfCFGs() {
    FILE* fp = fopen("D:\\Workspace\\github\\BUAA-compile\\hw7_code_optimization\\Output\\CFG.txt", "w");

    for (int i = 0; i < midEndModule->midEndFunctionsSize; i++) {
        CFG* cfg = midEndModule->CFGs[i];

        fprintf(fp, "================ CFG of Function #%d ================\n", i);
        fprintf(fp, "funcName = %s\n", midEndModule->midEndFunctions[i]->functionName);
        fprintf(fp, "CFGsize = %d\n", cfg->CFGsize);
        fprintf(fp, "CFG vars:\n");
        if (!cfg->varsSize) fprintf(fp, "\tNONE\n\n");
        for (int j = 0; j < cfg->varsSize; j++) {
            fprintf(fp, "\t%d\n", cfg->vars[j]->VarNum);
            // DEF
            fprintf(fp, "\t\tDEF blocks:{");
            if (!cfg->vars[j]->DefBlocksSize) fprintf(fp, " NONE");
            for (int k = 0; k < cfg->vars[j]->DefBlocksSize; k++)
                fprintf(fp, " %d", cfg->vars[j]->DefBlocks[k]);
            fprintf(fp, " }\n");
            // PHI
            fprintf(fp, "\t\tPHI blocks:{");
            if (!cfg->vars[j]->PhiBlocksSize) fprintf(fp, " NONE");
            for (int k = 0; k < cfg->vars[j]->PhiBlocksSize; k++)
                fprintf(fp, " %d", cfg->vars[j]->PhiBlocks[k]);
            fprintf(fp, " }\n");
        }
            
        fprintf(fp, "\n\n");

        for (int j = 0; j < cfg->CFGsize; j++) {
            CFGBasicBlock* block = cfg->CFGBasicBlocks[j];
            fprintf(fp, "BasicBlock %d:\n", block->id);
            /* --------- 是否可达 --------- */
            fprintf(fp, "reachable: %d\n", block->reachable);
            /* --------- DEF --------- */
            fprintf(fp, "DEFs:");
            if (!block->DefsSize) fprintf(fp, " NONE");
            for (int k = 0; k < block->DefsSize; k++)
                fprintf(fp, " %d", block->Defs[k]);
            fprintf(fp, "\n");
            /* --------- PHI --------- */
            fprintf(fp, "PHIs:");
            if (!block->phiInsSize) fprintf(fp, " NONE");
            for (int k = 0; k < block->phiInsSize; k++) 
                fprintf(fp, "\n\t\tvarNum:%d varType:%d predsSize:%d", block->phiInses[k]->varNum, block->phiInses[k]->varType, block->phiInses[k]->predsSize);
            fprintf(fp, "\n");
            /* --------- 前驱 --------- */
            fprintf(fp, "  Preds (%d): ", cfg->predsColSize[j]);
            if (cfg->predsColSize[j] == 0) {
                fprintf(fp, "None");
            } else {
                for (int k = 0; k < cfg->predsColSize[j]; k++) {
                    fprintf(fp, "%d ", cfg->preds[j][k]);
                }
            }
            fprintf(fp, "\n");
            /* --------- 后继 --------- */
            fprintf(fp, "  Succs (%d): ", cfg->succsColSize[j]);
            if (cfg->succsColSize[j] == 0) {
                fprintf(fp, "None");
            } else {
                for (int k = 0; k < cfg->succsColSize[j]; k++) {
                    fprintf(fp, "%d ", cfg->succs[j][k]);
                }
            }
            fprintf(fp, "\n");
            /* --------- 支配 --------- */
            fprintf(fp, "doms:");
            for (int k = 0; k < cfg->CFGsize; k++) 
                if (block->doms[k]) fprintf(fp, " %d", k);
            fprintf(fp, "\n");
            /* --------- 直接支配 --------- */
            fprintf(fp, "immDom: %d\n", block->immDom);
            /* --------- 支配树 --------- */
            fprintf(fp, "domTree: childCount:%d\n\tchildren:", block->DomTreeChildCount);
            if (!block->DomTreeChildCount) fprintf(fp, " None");
            for (int k = 0; k < cfg->CFGsize; k++) 
                if (block->DomTreeChildren[k]) fprintf(fp, " %d", k);
            fprintf(fp, "\n");
            /* --------- 支配边界 --------- */
            fprintf(fp, "DF:");
            if (!block->DFSize) fprintf(fp, " None");
            for (int k = 0; k < cfg->CFGsize; k++) 
                if (block->DF[k]) fprintf(fp, " %d", k);
            fprintf(fp, "\n\n");
        }

        fprintf(fp, "====================================================\n\n");
    }
    fclose(fp);
}
