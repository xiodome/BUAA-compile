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


void GVN() {
    for (CFGIdx = 0; CFGIdx < midEndModule->midEndFunctionsSize; CFGIdx++) { 
        int size = module->functions[midEndModule->midEndFunctions[CFGIdx]->llvmFuncIdx]->functionAramIdx + 512; 
        
        ExprKey** exprKeys = malloc((size + 8) * sizeof(ExprKey*)); // 仅初始化这个
        KeyMap** keyMaps = malloc(size * sizeof(KeyMap*)); // 存为常量的变量
        for (int i = 0; i < size; i++) {  // 初始化
            keyMaps[i] = malloc(sizeof(KeyMap));
            keyMaps[i]->source = -1; 
            keyMaps[i]->value = UNDEFVAL;
        }

        GVNBlock(0, exprKeys, 0, keyMaps);  // 核心
       
        free (exprKeys);
        for (int i = 0; i < size; i++) free(keyMaps[i]);
        free(keyMaps);
    }
}


void GVNBlock(int blockIdx, ExprKey** exprKeys, int keySize, KeyMap** keyMaps) { 
    // 拷贝
    int size = module->functions[midEndModule->midEndFunctions[CFGIdx]->llvmFuncIdx]->functionAramIdx + 512; 

    ExprKey** copyKeys = malloc((size + 8) * sizeof(ExprKey*));
    for (int i = 0; i < keySize; i++) copyKeys[i] = copyExprKeys(exprKeys[i]);
    int copySize = keySize;
    KeyMap** copyKeyMaps = malloc(size * sizeof(KeyMap*));
    for (int i = 0; i < size; i++) {
        copyKeyMaps[i] = malloc(sizeof(KeyMap));
        copyKeyMaps[i]->source = keyMaps[i]->source; 
        copyKeyMaps[i]->value = keyMaps[i]->value;
    }


    CFGBasicBlock* cfgBlock = midEndModule->CFGs[CFGIdx]->CFGBasicBlocks[blockIdx];

    // 先处理 phi
    for (int i = 0; i < cfgBlock->phiInsSize; i++) { 
        phiIns* phi = cfgBlock->phiInses[i];
        // 先换use
        for (int j = 0; j < phi->predsSize; j++) { 
            if (phi->predValsSource[j] == -1 || phi->predValsSource[j] != SOURCE_LOCAL) continue; 
            if (copyKeyMaps[phi->predVals[j]]->source == -1) continue;  // 有才需要替换
            phi->predValsSource[j] = copyKeyMaps[phi->predVals[j]]->source; 
            phi->predVals[j] = copyKeyMaps[phi->predVals[j]]->value;
        }
        // 再填def
        copyKeyMaps[phi->dst]->source = SOURCE_LOCAL;
        copyKeyMaps[phi->dst]->value = phi->dst;
    }


    // 拷贝全部的指令
    Instruction** copys = malloc(cfgBlock->instructionsSize * sizeof(Instruction*));
    for (int i = 0; i < cfgBlock->instructionsSize; i++) {  
        Instruction* ins = cfgBlock->instructions[i];
        copys[i] = copyInstrution(ins); 
    }


    // 用于存储处理之后的指令
    Instruction** temps = malloc(cfgBlock->instructionsSize * sizeof(Instruction*));
    int tempsSize = 0;

    // 遍历处理指令
    for (int i = 0; i < cfgBlock->instructionsSize; i++) {
        Instruction* ins = copys[i];
        // 先换use
        int start = (ins->opCode == LLVM__STORE || ins->opCode == LLVM__BR || ins->opCode == LLVM__RET || ins->opCode == LLVM__LABEL) ? 0 : 1; // 不换定义的

        for (; start < ins->valuesSize; start++) {
            if (ins->value_Source[start] != SOURCE_LOCAL) continue; // 虚拟寄存器
            if (copyKeyMaps[ins->value_Index[start]]->source == -1) continue;  // 有才需要替换
            ins->value_Source[start] = copyKeyMaps[ins->value_Index[start]]->source; 
            ins->value_Index[start] = copyKeyMaps[ins->value_Index[start]]->value;
        }

        // 再看是否为可换的expr 
        if (ins->opCode >= LLVM__CALL && ins->opCode <= LLVM__PHI && ins->opCode != LLVM__ZEXT && ins->opCode != LLVM__GETELEMENTPTR) {   // 要处理def
            int hasDef = (ins->opCode != LLVM__STORE && ins->opCode != LLVM__BR && ins->opCode != LLVM__RET && ins->opCode != LLVM__LABEL) ? 1 : 0;
            if (hasDef && (ins->opCode == LLVM__CALL && ins->type_Type[0] == LLVM__VOID)) hasDef = 0;
            
            if (hasDef) { // 有def
                // 直接填表
                copyKeyMaps[ins->value_Index[0]]->source = ins->value_Source[0];
                copyKeyMaps[ins->value_Index[0]]->value = ins->value_Index[0];
            }
            temps[tempsSize++] = ins;
            continue;
        }

        // 查表
        if (ins->opCode == LLVM__ZEXT) {
            if (ins->value_Source[1] == SOURCE_CONSTNUM) {
                copyKeyMaps[ins->value_Index[0]]->source = SOURCE_CONSTNUM;
                copyKeyMaps[ins->value_Index[0]]->value = ins->value_Index[1];
                continue;
            } else {
                ExprKey* key = newExprKey(LLVM__ZEXT, -1, ins->value_Index[0], ins->value_Source[0], 
                    ins->value_Index[1], ins->value_Source[1], -1, -1, -1, -1);
                int idx;
                if (findKey(copyKeys, copySize, key, &idx) == 0) { // 找到了
                    // 当前指令不需要了
                    copyKeyMaps[ins->value_Index[0]]->source = copyKeys[idx]->resSource;
                    copyKeyMaps[ins->value_Index[0]]->value = copyKeys[idx]->resIndex;
                } else {    // 没找到
                    copyKeys[copySize++] = key; // 新增一项
                    copyKeyMaps[ins->value_Index[0]]->source = ins->value_Source[0];
                    copyKeyMaps[ins->value_Index[0]]->value = ins->value_Index[0]; //把自己加入
                    temps[tempsSize++] = ins;
                }
            }
        } else if (ins->opCode == LLVM__GETELEMENTPTR) {
            int o2I = -1, o2S = -1;
            if (ins->valuesSize == 4)
                {o2I = ins->value_Index[3]; o2S = ins->value_Source[3];}
            ExprKey* key = newExprKey(LLVM__GETELEMENTPTR, -1, ins->value_Index[0], ins->value_Source[0], 
                    ins->value_Index[1], ins->value_Source[1], ins->value_Index[2], ins->value_Source[2], o2I, o2S);
            int idx;
            
            if (findKey(copyKeys, copySize, key, &idx) == 0) { // 找到了
                    // 当前指令不需要了
                    copyKeyMaps[ins->value_Index[0]]->source = copyKeys[idx]->resSource;
                    copyKeyMaps[ins->value_Index[0]]->value = copyKeys[idx]->resIndex;
                } else {    // 没找到
                    copyKeys[copySize++] = key; // 新增一项
                    copyKeyMaps[ins->value_Index[0]]->source = ins->value_Source[0];
                    copyKeyMaps[ins->value_Index[0]]->value = ins->value_Index[0]; //把自己加入
                    temps[tempsSize++] = ins;
                }
        } else {
            if (ins->value_Source[1] == SOURCE_CONSTNUM && ins->value_Source[2] == SOURCE_CONSTNUM) {
                int result;
                if (ins->opCode == LLVM__ADD) result = ins->value_Index[1] + ins->value_Index[2];
                else if (ins->opCode == LLVM__SUB) result = ins->value_Index[1] - ins->value_Index[2];
                else if (ins->opCode == LLVM__MUL) result = ins->value_Index[1] * ins->value_Index[2];
                else if (ins->opCode == LLVM__DIV) result = ins->value_Index[1] / ins->value_Index[2];
                else if (ins->opCode == LLVM__REM) result = ins->value_Index[1] % ins->value_Index[2];
                else {  // icmp
                    if (ins->cond == LLVM__EQ) result = (ins->value_Index[1] == ins->value_Index[2]);
                    else if (ins->cond == LLVM__NE) result = (ins->value_Index[1] != ins->value_Index[2]);
                    else if (ins->cond == LLVM__SGT) result = (ins->value_Index[1] > ins->value_Index[2]);
                    else if (ins->cond == LLVM__SGE) result = (ins->value_Index[1] >= ins->value_Index[2]);
                    else if (ins->cond == LLVM__SLT) result = (ins->value_Index[1] < ins->value_Index[2]);
                    else if (ins->cond == LLVM__SLE) result = (ins->value_Index[1] <= ins->value_Index[2]);
                }
                copyKeyMaps[ins->value_Index[0]]->source = SOURCE_CONSTNUM;
                copyKeyMaps[ins->value_Index[0]]->value = result;
                continue;
            } else {
                if (ins->value_Source[1] == SOURCE_CONSTNUM || ins->value_Source[2] == SOURCE_CONSTNUM) {
                    int pos = (ins->value_Source[1] == SOURCE_CONSTNUM) ? 0 : 1; // 常数在左边还是右边
                    int imm = ins->value_Index[pos + 1];
                    if (imm == 0 && (ins->opCode == LLVM__ADD || (ins->opCode == LLVM__SUB && pos == 1))) { // +-0
                        copyKeyMaps[ins->value_Index[0]]->source = ins->value_Source[2 - pos];
                        copyKeyMaps[ins->value_Index[0]]->value = ins->value_Index[2 - pos];
                        continue;
                    } else if (imm == 0 && (ins->opCode == LLVM__MUL || (ins->opCode == LLVM__DIV && pos == 0))) { // 0/
                        copyKeyMaps[ins->value_Index[0]]->source = SOURCE_CONSTNUM;
                        copyKeyMaps[ins->value_Index[0]]->value = 0;
                        continue;
                    } else if (imm == 1 && (ins->opCode == LLVM__MUL || (ins->opCode == LLVM__DIV && pos == 1))) { // 1
                        copyKeyMaps[ins->value_Index[0]]->source = ins->value_Source[2 - pos];
                        copyKeyMaps[ins->value_Index[0]]->value = ins->value_Index[2 - pos];  
                        continue;
                    } else if (imm == -1 && (ins->opCode == LLVM__REM && pos == 1)) {   // %-1
                        copyKeyMaps[ins->value_Index[0]]->source = SOURCE_CONSTNUM;
                        copyKeyMaps[ins->value_Index[0]]->value = 0;
                        continue;
                    }
                }
                ExprKey* key = newExprKey(ins->opCode, ins->cond, ins->value_Index[0], ins->value_Source[0], 
                    ins->value_Index[1], ins->value_Source[1], ins->value_Index[2], ins->value_Source[2], -1, -1);
                int idx;
                if (findKey(copyKeys, copySize, key, &idx) == 0) { // 找到了
                    // 当前指令不需要了
                    copyKeyMaps[ins->value_Index[0]]->source = copyKeys[idx]->resSource;
                    copyKeyMaps[ins->value_Index[0]]->value = copyKeys[idx]->resIndex;
                } else {    // 没找到
                    copyKeys[copySize++] = key; // 新增一项
                    copyKeyMaps[ins->value_Index[0]]->source = ins->value_Source[0];
                    copyKeyMaps[ins->value_Index[0]]->value = ins->value_Index[0]; //把自己加入
                    temps[tempsSize++] = ins;
                }
            }
        }
    }

    // 拷贝处理完的指令
    for (int i = 0; i < cfgBlock->instructionsSize; i++) free(cfgBlock->instructions[i]);
    free(cfgBlock->instructions); 
    free(copys);
    cfgBlock->instructionsSize = tempsSize;
    cfgBlock->instructions = malloc((tempsSize + 32) * sizeof(Instruction*));
    for (int i = 0; i < tempsSize; i++) {
        cfgBlock->instructions[i] = temps[i];
    }


    // 给后继块的 phi 填参数
    CFG* cfg = midEndModule->CFGs[CFGIdx];
    for (int i = 0; i < cfg->succsColSize[blockIdx]; i++) {
        CFGBasicBlock* succBlock = cfg->CFGBasicBlocks[cfg->succs[blockIdx][i]];
        for (int j = 0; j < succBlock->phiInsSize; j++) {
            phiIns* phi = succBlock->phiInses[j];
            for (int k = 0; k < phi->predsSize; k++) {
                if (phi->predValsSource[k] == -1 || phi->predValsSource[k] != SOURCE_LOCAL) continue;
                if (copyKeyMaps[phi->predVals[k]]->source == -1) continue;
                phi->predValsSource[k] = copyKeyMaps[phi->predVals[k]]->source;
                phi->predVals[k] = copyKeyMaps[phi->predVals[k]]->value;
            }
        }
    }

    // 递归 Dominator Tree 子节点
    for (int i = 0; i < midEndModule->CFGs[CFGIdx]->CFGsize; i++) {
        if (!cfgBlock->DomTreeChildren[i]) continue;
        GVNBlock(i, copyKeys, copySize, copyKeyMaps);
    }
    
    for (int i = 0; i < copySize; i++) free(copyKeys[i]);
    free(copyKeys);
    for (int i = 0; i < size; i++) free(copyKeyMaps[i]);
    free(copyKeyMaps);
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