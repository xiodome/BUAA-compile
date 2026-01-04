#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include"../global.h"


void flushInstructionVirtRegs() {  // 重构代码中的虚拟寄存器
    // CFG
    for (CFGIdx = 0; CFGIdx < midEndModule->midEndFunctionsSize; CFGIdx++) {
        CFG* cfg = midEndModule->CFGs[CFGIdx];
        int* varNums = malloc((module->functions[midEndModule->midEndFunctions[CFGIdx]->llvmFuncIdx]->functionAramIdx + 512) * sizeof(int));
        memset(varNums, -1, (module->functions[midEndModule->midEndFunctions[CFGIdx]->llvmFuncIdx]->functionAramIdx + 512) * sizeof(int)); // 初始化为-1
        // 形参不用变
        for (int i = 0; i < midEndModule->midEndFunctions[CFGIdx]->functionAramsSize; i++) varNums[i] = i;
        int newIdx = midEndModule->midEndFunctions[CFGIdx]->functionAramsSize; // 新下标
        // 哈希表 下标为原来的编号，值为新编号
        for (int blockIdx = 0; blockIdx < cfg->CFGsize; blockIdx++) {
            CFGBasicBlock* block = cfg->CFGBasicBlocks[blockIdx];
            if (!block->reachable) continue;    // 不可达块就不处理了
            int idx;
            // 先处理phi
            for (idx = 0; idx < block->phiInsSize; idx++) {   
                phiIns* ins = block->phiInses[idx];
                // 先给编号标值，再回填
                if (varNums[ins->dst] == -1) varNums[ins->dst] = newIdx++;
                ins->dst = varNums[ins->dst];
                // 前驱要等全部结束再回填      
            }   
            // 处理指令
            idx = (blockIdx == 0)? 0 : 1;   // 是否跳过标签
            for (; idx < block->instructionsSize; idx++) {
                Instruction* ins = block->instructions[idx];
                // 先给编号标值，再回填
                for (int i = 0; i < ins->valuesSize; i++) { 
                    if (ins->value_Source[i] != SOURCE_LOCAL) continue;
                    if (ins->value_Index[i] < 0) continue;
                    if (varNums[ins->value_Index[i]] == -1) varNums[ins->value_Index[i]] = newIdx++;
                    ins->value_Index[i] = varNums[ins->value_Index[i]];
                }
            }
        }
        // 回填 phi 指令前驱
        for (int blockIdx = 0; blockIdx < cfg->CFGsize; blockIdx++) {
            CFGBasicBlock* block = cfg->CFGBasicBlocks[blockIdx];
            if (!block->reachable) continue;    // 不可达块就不处理了
            for (int idx = 0; idx < block->phiInsSize; idx++) {   
                phiIns* ins = block->phiInses[idx];
                for (int i = 0; i < ins->predsSize; i++) {
                    if (ins->predValsSource[i] != SOURCE_LOCAL) continue;
                    if (varNums[ins->predVals[i]] == -1) varNums[ins->predVals[i]] = newIdx++;
                    ins->predVals[i] = varNums[ins->predVals[i]]; 
                }     
            } 
        }


        free(varNums);
    }
}




/*----------------------------------------- BASIC -----------------------------------------*/
char* phiToString(phiIns* ins) { // %result = phi <tpye> [ <val>, <label>] , ...
    char* string = malloc(1024 * sizeof(char));
    sprintf(string, "%%%d = phi i32 ", ins->dst);
   
    if (ins->varType != LLVM__I32) printf("\t\t\t phi should be type i32!\n");
    for (int i = 0; i < ins->predsSize; i++) {
        char temp[300], val[256];

        if (ins->predValsSource[i] == SOURCE_LOCAL) sprintf(val, "%%%d", ins->predVals[i]);
        else if (ins->predValsSource[i] == SOURCE_CONSTNUM) sprintf(val, "%d", ins->predVals[i]);
        else if (ins->predValsSource[i] == SOURCE_GLOBAL) sprintf(val, "@%s", module->globalVars[ins->predVals[i]]->varName);
        else if (ins->predValsSource[i] == SOURCE_STATIC) sprintf(val, "@%s", module->staticVars[ins->predVals[i]]->varName);
        else { // 这种情况是赋值没有覆盖所有分支的情况，出现未定义值，随便赋一个值就行了
            strcpy(val, "114514"); printf("why phi didn't assign! type:%d, val:%d?\n", ins->predValsSource[i], ins->predVals[i]);
        }

        sprintf(temp, "[ %s, %%label%d ]", val, ins->predLabels[i]);
        if (i != ins->predsSize - 1) strcat(temp, ", ");
        strcat(string, temp);
    }
    return string;
}




void freeCFGs() {
    for (int i = 0; i < midEndModule->midEndFunctionsSize; i++) {
        for (int j = 0; j < midEndModule->CFGs[i]->CFGsize; j++) {
            /*
            for (int k = 0; k < midEndModule->CFGs[i]->CFGBasicBlocks[j]->instructionsSize; k++) 
                free(midEndModule->CFGs[i]->CFGBasicBlocks[j]->instructions[k]);
            if (midEndModule->CFGs[i]->CFGBasicBlocks[j]->instructions)
                free(midEndModule->CFGs[i]->CFGBasicBlocks[j]->instructions);*/

            for (int k = 0; k < midEndModule->CFGs[i]->CFGBasicBlocks[j]->phiInsSize; k++) {
                free(midEndModule->CFGs[i]->CFGBasicBlocks[j]->phiInses[k]->predBlockIdxs);
                free(midEndModule->CFGs[i]->CFGBasicBlocks[j]->phiInses[k]->predLabels);
                free(midEndModule->CFGs[i]->CFGBasicBlocks[j]->phiInses[k]->predVals);
                free(midEndModule->CFGs[i]->CFGBasicBlocks[j]->phiInses[k]->predValsSource);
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



void fprintfMem2regInses() {
    // D:\\Workspace\\github\\BUAA-compile\\hw7_code_optimization\\Output\\mem2reg.txt
    // llvm_ir.txt
    FILE* MEM2REG = fopen("D:\\Workspace\\github\\BUAA-compile\\hw7_code_optimization\\Output\\mem2reg.txt", "w");
    
    fprintfLLVMNotInstructions(MEM2REG);
    fprintf(MEM2REG, "\n");

    char* temp1;
    for (int i = 0, j = 0; i < module->functionsSize; i++) {
        if (module->functions[i]->isCalled == 0) continue;
        fprintf(MEM2REG, "; func:%s\n", module->functions[i]->functionName); 
        {fprintf(MEM2REG, "%s", temp1 = functionToString(i)); free(temp1);}
        fprintf(MEM2REG, " {\n");   
        
        for (int k = 0; k < midEndModule->CFGs[j]->CFGsize; k++) {
            if (!midEndModule->CFGs[j]->CFGBasicBlocks[k]->reachable) continue;
            // 输出标签
            int l = 0;
            if (k) 
                { fprintf(MEM2REG, "%s\n", temp1 = instructionToString(midEndModule->CFGs[j]->CFGBasicBlocks[k]->instructions[0]));
                free(temp1);}
            else {fprintf(MEM2REG, "label0:\n");}

            for (l = 0; l < midEndModule->CFGs[j]->CFGBasicBlocks[k]->phiInsSize; l++) // 输出phi指令
                { fprintf(MEM2REG, "  %s\n", temp1 = phiToString(midEndModule->CFGs[j]->CFGBasicBlocks[k]->phiInses[l]));
                free(temp1);}

            l = (k == 0) ? 0 : 1;
            for (; l < midEndModule->CFGs[j]->CFGBasicBlocks[k]->instructionsSize; l++) {
                Instruction* instruction = midEndModule->CFGs[j]->CFGBasicBlocks[k]->instructions[l];
                fprintf(MEM2REG, "  %s\n", temp1 = instructionToString(instruction));
                free(temp1);

                if (l == midEndModule->CFGs[j]->CFGBasicBlocks[k]->instructionsSize - 1 && 
                    instruction->opCode == LLVM__BR && instruction->modifier)  // 存 phi 信息的 br 指令
                    fprintfBrWithPhi(MEM2REG, instruction);
            }
        }

        fprintf(MEM2REG, " }\n"); 
        
        fprintf(MEM2REG, "\n\n");
        j++;
    }
}


void exchangeMergedBasicBlock() {
    for (int i = 0; i < midEndModule->midEndFunctionsSize; i++) {
        for (int j = 0; j < midEndModule->CFGs[i]->CFGsize; j++) {
            
            MidEndBasicBlock* midBlock = midEndModule->midEndFunctions[i]->mergedBasicBlocks[j];
            CFGBasicBlock* cfgBlock = midEndModule->CFGs[i]->CFGBasicBlocks[j];
            
            if (!cfgBlock->instructionsSize) continue;
            free(midBlock->instructions);

            
            midBlock->instructionsSize = 0;
            midBlock->instructionsCapacity = cfgBlock->instructionsSize + cfgBlock->phiInsSize + 32;
            midBlock->instructions = malloc(midBlock->instructionsCapacity * sizeof(Instruction*));
            

            // 填标签
            if (j) midBlock->instructions[midBlock->instructionsSize++] = cfgBlock->instructions[0];
            // 填 phi (不填了)
            
            for (int k = 0; k < cfgBlock->phiInsSize; k++) {
                phiIns* ins = cfgBlock->phiInses[k];
                Instruction* phiIns = malloc(sizeof(Instruction));
                phiIns->opCode = LLVM__PHI;
                phiIns->typesSize = 1;
                phiIns->type_Type[0] = LLVM__I32; phiIns->type_Size[0] = 1;
                phiIns->valuesSize = 1; //+ 2 * ins->predsSize; (只存dst)
                phiIns->value_Source[0] = SOURCE_LOCAL; phiIns->value_Index[0] = ins->dst;
                /*
                for (int l = 0; l < phiIns->valuesSize; l++) {
                    phiIns->value_Source[2 * l + 1] = ins->predValsSource[l]; phiIns->value_Index[2 * l + 1] = ins->predVals[l];
                    phiIns->value_Source[2 * l + 2] = SOURCE_LABEL; phiIns->value_Index[2 * l + 2] = ins->predLabels[l];
                }*/
                midBlock->instructions[midBlock->instructionsSize++] = phiIns;
            }

            int k = (j == 0) ? 0 : 1;
            for (; k < cfgBlock->instructionsSize; k++) {
                midBlock->instructions[midBlock->instructionsSize++] = cfgBlock->instructions[k];
            }
                
        }
    }
}



ExprKey* newExprKey(int opCode, int icmpCond, int rI, int rS, int o0I, int o0S, int o1I, int o1S, int o2I, int o2S) {
    ExprKey* key = malloc(sizeof(ExprKey));
    key->opCode = opCode;
    key->icmpCond = icmpCond;

    key->resIndex = rI;
    key->resSource = rS;
    key->op0Index = o0I;
    key->op0Source = o0S;
    key->op1Index = o1I;
    key->op1Source = o1S;
    key->op2Index = o2I;
    key->op2Source = o2S;
    return key;
}

ExprKey* copyExprKeys(ExprKey* origin) {
    return newExprKey(origin->opCode, origin->icmpCond, origin->resIndex,
         origin->resSource, origin->op0Index, origin->op0Source, origin->op1Index, origin->op1Source, origin->op2Index, origin->op2Source);
}

int findKey(ExprKey** exprKeys, int keysSize, ExprKey* key, int* result) {  // 查找当前指令的key是否在keys里
    int flag = 1;   // 是否找到
    for (int i = 0; i < keysSize; i++) {
        if (key->opCode != exprKeys[i]->opCode) continue;
        if (key->opCode == LLVM__ZEXT) {    // 只用比较第一个操作数
            if (key->op0Source == exprKeys[i]->op0Source && key->op0Index == exprKeys[i]->op0Index) 
                {flag = 0; *result = i; break;} 

        } else if (key->opCode == LLVM__SUB || key->opCode == LLVM__DIV || key->opCode == LLVM__REM) {
            if (key->op0Source == exprKeys[i]->op0Source && key->op0Index == exprKeys[i]->op0Index &&
                key->op1Source == exprKeys[i]->op1Source && key->op1Index == exprKeys[i]->op1Index) // 两个操作数都要相同
                {flag = 0; *result = i; break;}

        } else if (key->opCode == LLVM__ADD || key->opCode == LLVM__MUL) {
            if ((key->op0Source == exprKeys[i]->op0Source && key->op0Index == exprKeys[i]->op0Index &&
                key->op1Source == exprKeys[i]->op1Source && key->op1Index == exprKeys[i]->op0Index) ||
                (key->op0Source == exprKeys[i]->op1Source && key->op0Index == exprKeys[i]->op0Index &&
                key->op1Source == exprKeys[i]->op0Source && key->op1Index == exprKeys[i]->op1Index))   // 可交换
                {flag = 0; *result = i; break;}

        } else if (key->opCode == LLVM__ICMP) {
            if (key->icmpCond == exprKeys[i]->icmpCond &&
               key->op0Source == exprKeys[i]->op0Source && key->op0Index == exprKeys[i]->op0Index &&
               key->op1Source == exprKeys[i]->op1Source && key->op1Index == exprKeys[i]->op1Index) //  比较类型同，操作数同
                {flag = 0; *result = i; break;}

            if (key->icmpCond == exprKeys[i]->icmpCond && (key->icmpCond ==  LLVM__EQ || key->icmpCond == LLVM__NE) &&
                ((key->op0Source == exprKeys[i]->op0Source && key->op0Index == exprKeys[i]->op0Index &&
                key->op1Source == exprKeys[i]->op1Source && key->op1Index == exprKeys[i]->op1Index) ||
                (key->op0Source == exprKeys[i]->op1Source && key->op0Index == exprKeys[i]->op1Index &&
                key->op1Source == exprKeys[i]->op0Source && key->op1Index == exprKeys[i]->op0Index))) // 可交换(== !=)
                {flag = 0; *result = i; break;}
            
            if (((key->icmpCond == LLVM__SGT && exprKeys[i]->icmpCond == LLVM__SLT) ||  // a > b == b < a
                 (key->icmpCond == LLVM__SLT && exprKeys[i]->icmpCond == LLVM__SGT) ||  // a < b == b > a
                 (key->icmpCond == LLVM__SGE && exprKeys[i]->icmpCond == LLVM__SLE) ||  // a >= b == b <= a
                 (key->icmpCond == LLVM__SLE && exprKeys[i]->icmpCond == LLVM__SGE)) && // a <= b == b >= a
                (key->op0Source == exprKeys[i]->op1Source && key->op0Index == exprKeys[i]->op1Index &&
                key->op1Source == exprKeys[i]->op0Source && key->op1Index == exprKeys[i]->op0Index))
                {flag = 0; *result = i; break;} 

        } else if (key->opCode == LLVM__GETELEMENTPTR) {
            if (key->op0Source == exprKeys[i]->op0Source && key->op0Index == exprKeys[i]->op0Index &&
                key->op1Source == exprKeys[i]->op1Source && key->op1Index == exprKeys[i]->op1Index &&
                (key->op2Source == exprKeys[i]->op2Source && key->op2Index == exprKeys[i]->op2Index))
                {flag = 0; *result = i; break;} 

        } else printf("unknown key opcode:%d\n", key->opCode);
    }
   
    return flag; // 找到则返回 0；
}



void fprintfBrWithPhi(FILE* MEM2REG, Instruction* ins) {
    int align = (ins->valuesSize == 1) ? 2 : 3;
    int offset = ins->valuesSize;
    for (int i = 0; i < ins->modifier; i++) {
        char string[300], val[256];
        sprintf(string, "%%%d = move ", ins->value_Index[offset + align * i]);   // dst
        // src
        if (ins->value_Source[offset + 1 + align * i] == SOURCE_LOCAL) sprintf(val, "%%%d", ins->value_Index[offset + 1 + align * i]);
        else if (ins->value_Source[offset + 1 + align * i] == SOURCE_CONSTNUM) sprintf(val, "%d", ins->value_Index[offset + 1 + align * i]);
        else if (ins->value_Source[offset + 1 + align * i] == SOURCE_GLOBAL) sprintf(val, "@%s", module->globalVars[ins->value_Source[offset + 1 + align * i]]->varName);
        else if (ins->value_Source[offset + 1 + align * i] == SOURCE_STATIC) sprintf(val, "@%s", module->staticVars[ins->value_Source[offset + 1 + align * i]]->varName);
        else { // 这种情况是赋值没有覆盖所有分支的情况，出现未定义值，随便赋一个值就行了
            strcpy(val, "114514"); printf("why phi didn't assign!\n");
        }
        strcat(string, val);
        if (align == 3) {   // label
            strcpy(val, "");
            sprintf(val, " %%label%d", ins->value_Index[offset + 2 + align * i]);
            strcat(string, val);
        }
        fprintf(MEM2REG, "  ;%s\n", string);
    }
}
