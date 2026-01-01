#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include"../global.h"

/*--------------GLOBAL--------------*/
int CFGIdx = 0;
int newVal = -1;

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
            // 处理后的指令
            block->instructions = NULL;
            block->instructionsSize = 0;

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
        int var[module->functions[func->llvmFuncIdx]->functionAramIdx + 10];
        int varSize = 0;
        for (int j = 0; j < func->mergedBasicBlocksSize; j++) {
            int varDef[module->functions[func->llvmFuncIdx]->functionAramIdx + 10];
            int varDefSize = 0;
            for (int k = 0; k < func->mergedBasicBlocks[j]->instructionsSize; k++) {
                Instruction* instruction = func->mergedBasicBlocks[j]->instructions[k];
                if (instruction->opCode == LLVM__ALLOCA) {
                    var[varSize++] = instruction->value_Index[0];
                }
                if (instruction->opCode == LLVM__STORE) {
                    int varIdx = instruction->value_Index[1];
                    int in = 0; // 先判断这个是不是alloca出来的
                    for (int l = 0; l < varSize; l++)
                        if (var[l] == varIdx) {in = 1; break;}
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
            cfgvar->VarNum = var[j];
            cfgvar->VarType = LLVM__I32;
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
                phi->dst = -1;  // phi指令的目标
                phi->predsSize = 0; // 之后才能确定
                phi->predVals = malloc(predsSize * sizeof(int));
                phi->predValsSource = malloc(predsSize * sizeof(int));
                phi->predLabels = malloc(predsSize * sizeof(int));
                phi->predBlockIdxs = malloc(predsSize * sizeof(int));

                block->phiInses[block->phiInsSize++] = phi;
            }
        }
    }
}


void mem2regRename() {
    for (CFGIdx = 0; CFGIdx < midEndModule->midEndFunctionsSize; CFGIdx++) {
        newVal = module->functions[midEndModule->midEndFunctions[CFGIdx]->llvmFuncIdx]->functionAramIdx + 100; // 保证唯一
        CFG* cfg = midEndModule->CFGs[CFGIdx];
        int** IncomingVals = malloc(3 * sizeof(int*));  // 0: 变量是哪个 1: SSA值 2: 类型
        IncomingVals[0] = malloc(cfg->varsSize * sizeof(int));
        IncomingVals[1] = malloc(cfg->varsSize * sizeof(int)); 
        IncomingVals[2] = malloc(cfg->varsSize * sizeof(int)); 

        for (int j = 0; j < cfg->varsSize; j++) {
            IncomingVals[0][j] = cfg->vars[j]->VarNum;
            IncomingVals[1][j] = UNDEFVAL; // 初始化：所有变量都为 undef
            IncomingVals[2][j] = UNDEFVAL; 
        }
        renameBlock(0, IncomingVals);  // 核心
        
        free(IncomingVals[0]); free(IncomingVals[1]); free(IncomingVals);
    }
}

void renameBlock(int blockIdx, int** originVals) {
    CFG* cfg = midEndModule->CFGs[CFGIdx];
    // 拷贝 IncomingVals
    int** IncomingVals = malloc(3 * sizeof(int*));
    IncomingVals[0] = malloc(cfg->varsSize * sizeof(int));
    IncomingVals[1] = malloc(cfg->varsSize * sizeof(int));
    IncomingVals[2] = malloc(cfg->varsSize * sizeof(int));
    for (int i = 0; i < cfg->varsSize; i++) {
        IncomingVals[0][i] = originVals[0][i];
        IncomingVals[1][i] = originVals[1][i];
        IncomingVals[2][i] = originVals[2][i];
    }
    
    CFGBasicBlock* cfgBlock = midEndModule->CFGs[CFGIdx]->CFGBasicBlocks[blockIdx];
    MidEndBasicBlock* midBlock = midEndModule->midEndFunctions[CFGIdx]->mergedBasicBlocks[blockIdx];

    // 初始化 mem2reg 后基本块中的指令
    cfgBlock->instructions = malloc((midBlock->instructionsSize + 32) * sizeof(Instruction*));
    cfgBlock->instructionsSize = 0;

    // 先处理phi指令
    for (int i = 0; i < cfgBlock->phiInsSize; i++) {    
        int varNum = cfgBlock->phiInses[i]->varNum;
        cfgBlock->phiInses[i]->dst = newVal; // 确定phi指令的dst
        for (int j = 0; j < cfg->varsSize; j++)
            if (IncomingVals[0][j] == varNum) {
                IncomingVals[1][j] = newVal++;    // 确定phi指令的dst
                IncomingVals[2][j] = SOURCE_LOCAL;
            }
    }

    // 拷贝全部的指令
    Instruction** tempInses = malloc((midBlock->instructionsSize + 32) * sizeof(Instruction*));
    for (int i = 0; i < midBlock->instructionsSize; i++) {  
        Instruction* ins = midBlock->instructions[i];
        tempInses[i] = copyInstrution(ins); 
    }

    // 顺序扫描普通指令
    for (int i = 0; i < midBlock->instructionsSize; i++) {
        Instruction* ins = tempInses[i];
        if (ins->opCode == LLVM__ALLOCA) continue; // 直接删除

        else if (ins->opCode == LLVM__STORE && ins->value_Source[1] == SOURCE_LOCAL) {
            int varNum = ins->value_Index[1];
            for (int j = 0; j < cfg->varsSize; j++)
                if (IncomingVals[0][j] == varNum) { 
                    IncomingVals[1][j] = ins->value_Index[0];
                    IncomingVals[2][j] = ins->value_Source[0];
                }

        } else if (ins->opCode == LLVM__LOAD && ins->value_Source[1] == SOURCE_LOCAL) {
            int varNum = ins->value_Index[1];
            int IncomingVal = -2, IncomingType = -2;
            for (int j = 0; j < cfg->varsSize; j++)
                if (IncomingVals[0][j] == varNum) 
                    { IncomingVal = IncomingVals[1][j]; IncomingType = IncomingVals[2][j];}
            if (IncomingType == -2) continue;

            // 替换
            int dst = ins->value_Index[0];
            for (int j = i + 1; j < midBlock->instructionsSize; j++) {
                Instruction* ins = tempInses[j];
                if (ins->opCode == LLVM__STORE && ins->value_Index[1] == dst && ins->value_Source[1] == SOURCE_LOCAL) break;
                if (ins->opCode == LLVM__LOAD && ins->value_Index[0] == dst && ins->value_Source[0] == SOURCE_LOCAL) break;
                for (int k = 0; k < ins->valuesSize; k++) {
                    if (ins->value_Index[k] == dst && ins->value_Source[k] == SOURCE_LOCAL)  
                        { ins->value_Index[k] = IncomingVal;  ins->value_Source[k] = IncomingType;}
                }
                    
            }
        }   
    }

    // 拷贝全部的指令
    for (int i = 0; i < midBlock->instructionsSize; i++) {  
        Instruction* ins =tempInses[i];
        if (ins->opCode == LLVM__ALLOCA && ins->type_Type[0] == LLVM__I32) continue;
        if ((ins->opCode == LLVM__STORE || ins->opCode == LLVM__LOAD) && ins->value_Source[1] == SOURCE_LOCAL) {
            int varNum = ins->value_Index[1], flag = 0;
            for (int i = 0; i < cfg->varsSize; i++) if (cfg->vars[i]->VarNum == varNum) flag = 1;
            if (flag) continue;
        }
        cfgBlock->instructions[cfgBlock->instructionsSize++] = copyInstrution(ins); 
        free(ins);
    }
    free(tempInses);


    // 给后继块的 phi 填参数
    for (int i = 0; i < cfg->succsColSize[blockIdx]; i++) {
        int labelNum = midBlock->labelNum;

        CFGBasicBlock* succBlock = cfg->CFGBasicBlocks[cfg->succs[blockIdx][i]];
        for (int j = 0; j < succBlock->phiInsSize; j++) {
            int idx = 0;
            for (; IncomingVals[0][idx] != succBlock->phiInses[j]->varNum; idx++);

            phiIns* phi = succBlock->phiInses[j];
            phi->predBlockIdxs[phi->predsSize] = blockIdx;
            phi->predLabels[phi->predsSize] = labelNum;
            phi->predVals[phi->predsSize] = IncomingVals[1][idx];
            phi->predValsSource[phi->predsSize++] = IncomingVals[2][idx];
        }
    }

    // 递归 Dominator Tree 子节点
    for (int i = 0; i < cfg->CFGsize; i++) {
        if (!cfgBlock->DomTreeChildren[i]) continue;
        renameBlock(i, IncomingVals);
    }
    free(IncomingVals[0]); free(IncomingVals[1]); free(IncomingVals[2]); free(IncomingVals);
}



void eliminatePhi() {   // 消 phi
    for (CFGIdx = 0; CFGIdx < midEndModule->midEndFunctionsSize; CFGIdx++) {
        CFG* cfg = midEndModule->CFGs[CFGIdx];
        for (int blockIdx = 0; blockIdx < cfg->CFGsize; blockIdx++) {
            CFGBasicBlock* block = cfg->CFGBasicBlocks[blockIdx];
            if (!block->reachable ||!block->phiInsSize) continue; // 不可达或没有phi直接跳过
            for (int i = 0; i < block->phiInsSize; i++) {
                for (int j = 0; j < block->phiInses[i]->predsSize; j++) {   // 找到phi指令的前驱块
                    CFGBasicBlock* predBlock = cfg->CFGBasicBlocks[block->phiInses[i]->predBlockIdxs[j]];
                    // 给末尾的br指令加信息
                    Instruction* brIns = predBlock->instructions[predBlock->instructionsSize - 1];
                    if (brIns->opCode != LLVM__BR) 
                        {printf("wrong! block should end with BR, blockIdx:%d\n", block->phiInses[i]->predBlockIdxs[j]); return;}
                    if (brIns->modifier == INS_NO_MODIFIER) brIns->modifier = 0;    // 用作记录move指令的数量

                    int align = (brIns->valuesSize == 1) ? 2 : 3;
                    if (align == 2) {   // 无条件跳转
                        // 每个phi记录2个信息： dst src
                        brIns->value_Source[1 + align * brIns->modifier] = SOURCE_LOCAL;    // phi 的目标
                        brIns->value_Index[1 + align * brIns->modifier] = block->phiInses[i]->dst;
                        brIns->value_Source[2 + align * brIns->modifier] = block->phiInses[i]->predValsSource[j];    // src 源目标
                        brIns->value_Index[2 + align * brIns->modifier] = block->phiInses[i]->predVals[j]; 
                    } else { // 条件跳转
                        // 每个phi记录3个信息： dst src label
                        brIns->value_Source[3 + align * brIns->modifier] = SOURCE_LOCAL;    // phi 的目标
                        brIns->value_Index[3 + align * brIns->modifier] = block->phiInses[i]->dst;
                        brIns->value_Source[4 + align * brIns->modifier] = block->phiInses[i]->predValsSource[j];    // src 源目标
                        brIns->value_Index[4 + align * brIns->modifier] = block->phiInses[i]->predVals[j]; 
                        brIns->value_Source[5 + align * brIns->modifier] = SOURCE_LABEL;    // 跳转到的标签
                        brIns->value_Index[5 + align * brIns->modifier] = midEndModule->midEndFunctions[CFGIdx]->mergedBasicBlocks[blockIdx]->labelNum;
                    }
                    brIns->modifier++;
                }  
            }
        }
    }
}