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
            fprintf(fp, "\n\n");
        }

        fprintf(fp, "====================================================\n\n");
    }
    fclose(fp);
}