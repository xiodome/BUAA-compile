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

/*---------------------------------------------Data和RoData段---------------------------------------------*/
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
    char* mipsStr = malloc((2 * LLVMStringSize) * sizeof(char));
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


/*---------------------------------------------Text段---------------------------------------------*/
void initialText() {
    mipsMoudle->Text = malloc(sizeof(MIPSText));

    mipsMoudle->Text->mipsFuncsSize = midEndModule->midEndFunctionsSize;
    mipsMoudle->Text->mipsFuncs = malloc(mipsMoudle->Text->mipsFuncsSize * sizeof(MIPSFunc*));

    for (int i = 0; i < mipsMoudle->Text->mipsFuncsSize; i++) {
        MIPSFunc* func = malloc(sizeof(MIPSFunc));
        strcpy(func->funcName, midEndModule->midEndFunctions[i]->functionName);
        func->funcAramsSize = midEndModule->midEndFunctions[i]->functionAramsSize;
        func->basicBlocksSize = 0;
        func->basicBlocks = malloc((midEndModule->midEndFunctions[i]->mergedBasicBlocksSize + 4) * sizeof(MIPSBasicBlock*));    // 实际上+2好像就够
        func->virtRegsSize = module->functions[midEndModule->midEndFunctions[i]->llvmFuncIdx]->functionAramIdx;
        func->virtRegs = calloc(func->virtRegsSize + 128, sizeof(VirtReg*));
        func->spillOffset = 0;  // 默认偏移为0
        func->frameSize = func->virtRegsSize * 4 + 1 * 4 + 40 * 4;    // 栈帧大小: 虚拟寄存器 + $ra + 8 个冗余

        // 函数序言和函数尾声
        func->funcHeadSize = 0;
        func->funcHead = calloc((func->funcAramsSize + 8), sizeof(MIPSInstruction*));
        func->funcTail = calloc(8, sizeof(MIPSInstruction*));
        
        mipsMoudle->Text->mipsFuncs[i] = func;

        initialMipsBasicBlock(i);
        func->frameSize += 4 * initialVirtReg(i);  // 增加栈帧大小
        initialAramsOffset(i);
   
    }

    for (int idx = $zero; idx <= $ra; idx++) {
        mipsMoudle->Text->physRegs[idx] = malloc(sizeof(PhysReg));
        mipsMoudle->Text->physRegs[idx]->physRegNum = idx;
        mipsMoudle->Text->physRegs[idx]->virtRegNum = PHYSREG_NO_USED; }
}

void initialMipsBasicBlock(int funcIdx) {
    MIPSFunc* mipsFunc = mipsMoudle->Text->mipsFuncs[funcIdx];
    MidEndFunction* midEndFunc = midEndModule->midEndFunctions[funcIdx];

    for (int i = 0; i < midEndFunc->mergedBasicBlocksSize; i++) {
        if (optimizationLevel_midend == OPTIMIZATION_LEVEL_BASIC && midEndModule->CFGs[funcIdx]->CFGBasicBlocks[i]->reachable != 1) 
            continue; // 不可达直接跳过
        if (i != 0 && midEndFunc->mergedBasicBlocks[i]->lastBlockSize == 0) 
            continue; // 不是第一个基本块且没有前驱的直接不翻译了
        MIPSBasicBlock* mipsBlock = malloc(sizeof(MIPSBasicBlock));
        mipsBlock->midEndBlock = midEndFunc->mergedBasicBlocks[i];
        mipsBlock->instructionsSize = 0;
        mipsBlock->instructionsCapacity = midEndFunc->mergedBasicBlocks[i]->instructionsSize + 64;  // 不好说够不够用
        mipsBlock->instructions = malloc(mipsBlock->instructionsCapacity * sizeof(MIPSInstruction*));

        mipsFunc->basicBlocks[mipsFunc->basicBlocksSize++] = mipsBlock;
    }
    //printf("func:%s blockSize:%d\n",mipsMoudle->Text->mipsFuncs[funcIdx]->funcName, mipsFunc->basicBlocksSize);
}

int initialVirtReg(int funcIdx) {   // 返回alloca分配数组总的大小
    MIPSFunc* mipsFunc = mipsMoudle->Text->mipsFuncs[funcIdx];
    for (int i = 0; i < mipsFunc->virtRegsSize + 128; i++) { // 初始化虚拟寄存器群
        VirtReg* vreg = malloc(sizeof(VirtReg));
        vreg->isInLoop = 0; vreg->leftCall = 0; vreg->offset = -1; vreg->physRegNum = VIRTREG_NO_USED; vreg->virtRegNum= i;
        vreg->isConst = 0;
        mipsFunc->virtRegs[i] = vreg;
    }
    // 遍历指令,对所有虚拟寄存器进行处理
    int returnSize = 0;
    for (int i = 0; i < mipsFunc->basicBlocksSize; i++) {
        MidEndBasicBlock* midEndBlock = mipsFunc->basicBlocks[i]->midEndBlock;
        //if (optimizationLevel_midend == OPTIMIZATION_LEVEL_BASIC && midEndModule->CFGs[funcIdx]->CFGBasicBlocks[i]->reachable != 1) 
            //continue; // 不可达直接跳过
        if (i != 0 && midEndBlock->lastBlockSize == 0) 
            continue; // 不是第一个基本块且没有前驱的直接不翻译了
        
        int flag = midEndBlock->isInLoop;
        for (int j = 0; j < midEndBlock->instructionsSize; j++) {
            int valueSize = midEndBlock->instructions[j]->valuesSize; 
            for (int k = 0; k < valueSize; k++) { 
                if (midEndBlock->instructions[j]->value_Source[k] == SOURCE_LOCAL) { 
                    int idx = midEndBlock->instructions[j]->value_Index[k];
                    if (idx < 0) continue;
                    mipsFunc->virtRegs[idx]->leftCall++; 
                    if (flag) mipsFunc->virtRegs[idx]->isInLoop = 1; }
            } 
            
            if (optimizationLevel_midend >= OPTIMIZATION_LEVEL_BASIC && j == midEndBlock->instructionsSize - 1 // phi 指令
                && midEndBlock->instructions[j]->opCode == LLVM__BR && midEndBlock->instructions[j]->modifier != -1) {    // move 也算 call
                    int offset = midEndBlock->instructions[j]->valuesSize, align = (offset == 1) ? 2 : 3;
                    for (int l = 0; l < midEndBlock->instructions[j]->modifier; l++) { // dst 和 src 都算
                        mipsFunc->virtRegs[midEndBlock->instructions[j]->value_Index[offset + align * l]]->leftCall++;  // dst
                        if (midEndBlock->instructions[j]->value_Source[1 + offset + align * l] == SOURCE_LOCAL)
                            mipsFunc->virtRegs[midEndBlock->instructions[j]->value_Index[1 + offset + align * l]]->leftCall++;  // src
                    }
                }
                
                /*
            if (optimizationLevel_midend >= OPTIMIZATION_LEVEL_BASIC) {    // 对于在循环内的变量 leftcall+1
                for (int i = 0; i < mipsFunc->virtRegsSize + 128; i++) { // 初始化虚拟寄存器群
                    if (mipsFunc->virtRegs[i]->isInLoop && mipsFunc->virtRegs[i]->leftCall) mipsFunc->virtRegs[i]->leftCall++;
                }
            }*/

            if (midEndBlock->instructions[j]->opCode == LLVM__ALLOCA && midEndBlock->instructions[j]->type_Size[0] > 1)
                returnSize += midEndBlock->instructions[j]->type_Size[0];
        }
    } 
    return returnSize;
}

void initialAramsOffset(int funcIdx) {  // 初始化参数的偏移(是从调用者带来的)
    MIPSFunc* mipsFunc = mipsMoudle->Text->mipsFuncs[funcIdx];
    for (int i = 0; i < mipsFunc->funcAramsSize; i++) {
        mipsFunc->virtRegs[i]->offset = mipsFunc->frameSize + 4 * (mipsFunc->funcAramsSize - 1 - i);
        if (midEndModule->midEndFunctions[funcIdx]->functionArams[i] == LLVM__I32_PTR)
        mipsFunc->virtRegs[i]->isConst = 1; //数组参数不能改
    }
}


MIPSInstruction* newMipsInstruction(int opCode, int rs, int rt, int rd, int imm, int offset, int s, char* label) {
    MIPSInstruction* ins = malloc(sizeof(MIPSInstruction));
    ins->opCode = opCode;
    ins->rs = rs; ins->rt = rt; ins->rd = rd;
    ins->imm = imm;
    ins->offset = offset;
    ins->s = s;
    if (label != NULL) strcpy(ins->label, label);
    else ins->label[0] = '\0';  // 要设为空
    return ins;
}

void addMipsInstructionToMipsBasicBlock(MIPSBasicBlock* block, MIPSInstruction* ins) {
    if (block->instructionsSize >= block->instructionsCapacity) {
        block->instructionsCapacity *= 2;
        block->instructions = realloc(block->instructions, block->instructionsCapacity * sizeof(MIPSInstruction*));
        if (block->instructions == NULL) printf("MipsInstructions Memory allocation failed!\n");
    }

    block->instructions[block->instructionsSize++] = ins;
}