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

        for (int j = 0; j < cfg->CFGsize; j++) {
            MidEndBasicBlock* midBlock = func->mergedBasicBlocks[j];
            CFGBasicBlock* block = malloc(sizeof(CFGBasicBlock));
            block->id = j;
            // 初始化支配块信息
            // Dom(Entry) = {Entry}; Dom(B) = 所有基本块 (B ≠ entry)
            block->domsSize = j ? cfg->CFGsize : 1; // 0 为 entry 块
            block->doms = calloc(cfg->CFGsize, sizeof(int));
            for (int k = 0; k < block->domsSize; k++)
                block->doms[k] = 1; // 用哈希表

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


void getDoms() { // 获取每个基本块的支配块
    CFG** cfgs = midEndModule->CFGs;
    for (int i = 0; i < midEndModule->midEndFunctionsSize; i++) {
        int change = 1;
        // dom(B) = {B} ⋃ ( ⋂ Dom(P) ), P ∈ pred(B)
        while (change) {
            change = 0;
            for (int j = 1; j < cfgs[i]->CFGsize; j++) { // entry 不会变
                int after[cfgs[i]->CFGsize], afterSize = 0;
                // ⋂ Dom(P)
                for (int k = 0; k < cfgs[i]->CFGsize; k++) { // 遍历所有基本块
                    int in = 1;
                    for (int l = 0; l < cfgs[i]->predsColSize[j]; l++) { // 遍历所有前驱
                        int id = cfgs[i]->preds[j][l];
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



void freeCFGs() {
    for (int i = 0; i < midEndModule->midEndFunctionsSize; i++) {
        for (int j = 0; j < midEndModule->CFGs[i]->CFGsize; j++) {
            free(midEndModule->CFGs[i]->CFGBasicBlocks[j]);
            free(midEndModule->CFGs[i]->preds[j]);
            free(midEndModule->CFGs[i]->succs[j]);
        }
        free(midEndModule->CFGs[i]->CFGBasicBlocks);
        free(midEndModule->CFGs[i]->preds);
        free(midEndModule->CFGs[i]->predsColSize);
        free(midEndModule->CFGs[i]->succs);
        free(midEndModule->CFGs[i]->succsColSize);
    }
    free(midEndModule->CFGs);
}


void fprintfCFGs() {
    FILE* fp = fopen("D:\\Workspace\\github\\BUAA-compile\\hw7_code_optimization\\Output\\CFG.txt", "w");

    for (int i = 0; i < midEndModule->midEndFunctionsSize; i++) {
        CFG* cfg = midEndModule->CFGs[i];

        fprintf(fp, "================ CFG of Function #%d ================\n", i);
        fprintf(fp, "funcName = %s\n", midEndModule->midEndFunctions[i]->functionName);
        fprintf(fp, "CFGsize = %d\n\n", cfg->CFGsize);

        for (int j = 0; j < cfg->CFGsize; j++) {
            CFGBasicBlock* block = cfg->CFGBasicBlocks[j];
            fprintf(fp, "BasicBlock %d:\n", block->id);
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
            fprintf(fp, "\n\n");
        }

        fprintf(fp, "====================================================\n\n");
    }
    fclose(fp);
}