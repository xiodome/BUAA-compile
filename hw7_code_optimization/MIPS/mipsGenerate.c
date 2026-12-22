#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include"../global.h"

/*--------------GLOBAL--------------*/
int mipsFuncIdx = 0;
int mipsBlockIdx = 0;

int instructionIdx = 0;

void MIPSGenerate() {   // 生成最终MIPS代码
    for (mipsFuncIdx = 0; mipsFuncIdx < mipsMoudle->Text->mipsFuncsSize; mipsFuncIdx++) {
        initialPhysRegsAndQueue();  // 初始化物理寄存器以及两个队列

        mipsFuncHeadGenerate(); // 所有函数都需要函数序言
        for(mipsBlockIdx = 0; mipsBlockIdx < mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocksSize; mipsBlockIdx++) {
            MidEndBasicBlock* midEndBlock = mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx]->midEndBlock;
            for (instructionIdx = 0; instructionIdx < midEndBlock->instructionsSize; instructionIdx++) {
                Instruction* ins = midEndBlock->instructions[instructionIdx];
                LLVMInsToMIPSIns(ins);
            }
        }
        // 非main函数需要完成函数尾声
        if (mipsFuncIdx != mipsMoudle->Text->mipsFuncsSize - 1) mipsFuncTailGenerate();
        else mainFuncTailGenerate();
    }
}


// 函数序言： 分配栈帧+保存$ra+保存数组
void mipsFuncHeadGenerate() {
    MIPSFunc* func = mipsMoudle->Text->mipsFuncs[mipsFuncIdx];    
    MIPSInstruction* allocaFrame = // addiu $sp, $sp, -frameSize
        newMipsInstruction(MIPS__ADDIU, $sp, MIPSINS_NO_rt, $sp, -func->frameSize, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);   
    MIPSInstruction* save$ra = // sw $ra, [frameSize - 4]($sp)
        newMipsInstruction(MIPS__SW, $sp, $ra, MIPSINS_NO_rd, MIPSINS_NO_imm, func->frameSize - 4, MIPSINS_NO_s, NULL);
    func->funcHead[func->funcHeadSize++] = allocaFrame;
    func->funcHead[func->funcHeadSize++] = save$ra;
    
    for (int i = 0; i < func->funcAramsSize; i++) {
        if (midEndModule->midEndFunctions[mipsFuncIdx]->functionArams[i] == LLVM__I32_PTR ) { // mem2reg之后要把所有参数都load出来
            // || optimizationLevel_midend >= OPTIMIZATION_LEVEL_BASIC
            VirtReg* virtReg = mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->virtRegs[i];
            int physRegNum = getPhysRegNum(i, 0, 0);    // 把数组lw出来
            MIPSInstruction* lwIns = 
                newMipsInstruction(MIPS__LW, $sp, physRegNum, MIPSINS_NO_rd, MIPSINS_NO_imm, virtReg->offset, MIPSINS_NO_s, NULL);
            func->funcHead[func->funcHeadSize++] = lwIns;
            // 不是真的指令、不用flush
        }
    }
}

// 函数尾声： 恢复$ra+恢复栈帧+返回
void mipsFuncTailGenerate() {
    MIPSFunc* func = mipsMoudle->Text->mipsFuncs[mipsFuncIdx];
    char* label = malloc((8 + strlen(func->funcName)));
    sprintf(label, "%s_tail", func->funcName);
    MIPSInstruction* funcTailLable 
        = newMipsInstruction(MIPS__LABEL, MIPSINS_NO_rs, MIPSINS_NO_rt, MIPSINS_NO_rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, label);
    MIPSInstruction* restore$ra = // lw $ra, [frameSize - 4]($sp)
        newMipsInstruction(MIPS__LW, $sp, $ra, MIPSINS_NO_rd, MIPSINS_NO_imm, func->frameSize - 4, MIPSINS_NO_s, NULL);
    MIPSInstruction* restoreFrame = // addiu $sp, $sp, frameSize
        newMipsInstruction(MIPS__ADDIU, $sp, MIPSINS_NO_rt, $sp, func->frameSize, MIPSINS_NO_offset, MIPSINS_NO_s, NULL); 
    MIPSInstruction* ret = // jr $ra
        newMipsInstruction(MIPS__JR, $ra, MIPSINS_NO_rt, MIPSINS_NO_rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
    func->funcTail[0] = funcTailLable;
    func->funcTail[1] = restore$ra;
    func->funcTail[2] = restoreFrame;
    func->funcTail[3] = ret;
}

// main 函数尾声处理
void mainFuncTailGenerate() {
    MIPSFunc* func = mipsMoudle->Text->mipsFuncs[mipsFuncIdx];
    char* label = malloc((8 + strlen(func->funcName)));
    sprintf(label, "%s_tail", func->funcName);
    MIPSInstruction* funcTailLable 
        = newMipsInstruction(MIPS__LABEL, MIPSINS_NO_rs, MIPSINS_NO_rt, MIPSINS_NO_rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, label);
    MIPSInstruction* liIns 
        = newMipsInstruction(MIPS__LI, $v0, MIPSINS_NO_rt, MIPSINS_NO_rd, 10, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
    MIPSInstruction* syscallIns 
        = newMipsInstruction(MIPS__SYSCALL, MIPSINS_NO_rs, MIPSINS_NO_rt, MIPSINS_NO_rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
    func->funcTail[0] = funcTailLable;
    func->funcTail[1] = liIns;
    func->funcTail[2] = syscallIns;
}

// 指令转换
void LLVMInsToMIPSIns(Instruction* ins) {
    int opcode = ins->opCode;

    if (opcode >= LLVM__ADD && opcode <= LLVM__REM) calculateInsToMipsIns(ins);
    else if (opcode == LLVM__ICMP) icmpInsToMipsIns(ins);
    else if (opcode == LLVM__CALL) callInsToMipsIns(ins);
    else if (opcode >= LLVM__LOAD && opcode <= LLVM__ALLOCA) memInsToMipsIns(ins);
    else if (opcode == LLVM__GETELEMENTPTR) getElementptrInsToMipsIns(ins);
    else if (opcode == LLVM__BR) brInsToMipsIns(ins);
    else if (opcode == LLVM__RET) retInsToMipsIns(ins);
    else if (opcode == LLVM__LABEL) {
        char* label = malloc(192 * sizeof(char));
        sprintf(label, "%s_label%d", mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->funcName, ins->value_Index[0]);
        MIPSInstruction* mipsIns = newMipsInstruction(MIPS__LABEL, MIPSINS_NO_rs, MIPSINS_NO_rt, MIPSINS_NO_rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, label);
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], mipsIns);
    
    } else if (opcode == LLVM__ZEXT) zextInsToMipsIns(ins);
    else if (opcode == LLVM__PHI) phiInsToMipsIns(ins);
    else printf("unknow opcode:%d\n", opcode);
}



void calculateInsToMipsIns(Instruction* ins) {  // 运算指令转换
    int rs = -1, rt = -1, rd = getPhysRegNum(ins->value_Index[0], 0, 0); 
    int vRegNum1 = ins->value_Index[0], vRegNum2 = -1, vRegNum3 = -1;    // 生成完指令后要清除
    int imm = -1, pos = -1;   // 立即数要判断是左边(0)还是右边(1)

    // 处理两个常数的情况 直接用 li
    if (ins->value_Source[1] == SOURCE_CONSTNUM && ins->value_Source[2] == SOURCE_CONSTNUM) {
        int result;
        if (ins->opCode == LLVM__ADD) result = ins->value_Index[1] + ins->value_Index[2];
        else if (ins->opCode == LLVM__SUB) result = ins->value_Index[1] - ins->value_Index[2];
        else if (ins->opCode == LLVM__MUL) result = ins->value_Index[1] * ins->value_Index[2];
        else if (ins->opCode == LLVM__DIV) result = ins->value_Index[1] / ins->value_Index[2];
        else if (ins->opCode == LLVM__REM) result = ins->value_Index[1] % ins->value_Index[2];
        else printf("calculate unknow opCode:%d\n", ins->opCode);

        MIPSInstruction* liIns = newMipsInstruction(MIPS__LI, rd, MIPSINS_NO_rt, MIPSINS_NO_rd, result, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], liIns);
        flushWastedReg(vRegNum1);
        return;
    }

    if (ins->value_Source[1] == SOURCE_CONSTNUM) {
        rs = getPhysRegNum(ins->value_Index[2], 1, 0); imm = ins->value_Index[1]; pos = 0; vRegNum3 = ins->value_Index[2]; }
    else if (ins->value_Source[2] == SOURCE_CONSTNUM) {
        rs = getPhysRegNum(ins->value_Index[1], 1, 0); imm = ins->value_Index[2]; pos = 1; vRegNum2 = ins->value_Index[1]; }
    else { 
        rs = getPhysRegNum(ins->value_Index[1], 1, 0); rt = getPhysRegNum(ins->value_Index[2], 1, 0); 
        vRegNum2 = ins->value_Index[1]; vRegNum3 = ins->value_Index[2]; }


    MIPSInstruction* mipsIns;
    int opCode = ins->opCode;

    if (opCode == LLVM__ADD || opCode == LLVM__SUB) {
        if (rt != -1) {
            if (opCode == LLVM__ADD) mipsIns = newMipsInstruction(MIPS__ADDU, rs, rt, rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
            else mipsIns = newMipsInstruction(MIPS__SUBU, rs, rt, rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
        } else {    // imm
            if (opCode == LLVM__SUB) { // 减法要判断常数在哪边 (没有subi，用addi)
                if (pos == 0) { // 左边要倒置操作数
                    MIPSInstruction* subIns 
                        = newMipsInstruction(MIPS__SUBU, $zero, rs, $v1, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
                    addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], subIns);
                    rs = $v1;     
                } else imm = -imm;  // 在右边直接倒置立即数即可
            }
            if (imm < -32760 || imm > 32760) {  // addi 立即数溢出 用li和add
                MIPSInstruction* liIns 
                    = newMipsInstruction(MIPS__LI, $k1, MIPSINS_NO_rt, MIPSINS_NO_rd, imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
                addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], liIns);
                mipsIns = newMipsInstruction(MIPS__ADDU, rs, $k1, rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);

            } else mipsIns = newMipsInstruction(MIPS__ADDI, rs, MIPSINS_NO_rt, rd, imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
        }
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], mipsIns); 
    
    } else {  // 乘除取余
        if (rt == -1) { // imm

            int tow = 1, i = 0, flag = 0;
            for (; i < 32; i++) {
                if (imm == -tow) {flag = 1; break;}
                tow = tow << i;
            }
            if (flag == 1) {
                if (opCode == LLVM__MUL) {
                    MIPSInstruction* subuIns = newMipsInstruction(MIPS__SUBU, $zero, rd, rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
                    addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], subuIns);
                    MIPSInstruction* sllIns = newMipsInstruction(MIPS__SLL, MIPSINS_NO_rs, rs, rd, MIPSINS_NO_imm, MIPSINS_NO_offset, i, NULL);
                    addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], sllIns);
                    // 更新虚拟寄存器
                    flushWastedReg(vRegNum1);
                    if (vRegNum2 != -1) flushWastedReg(vRegNum2);
                    if (vRegNum3 != -1) flushWastedReg(vRegNum3);
                    return;
                } else if (opCode == LLVM__DIV && pos == 1) {   // imm 在右边
                    MIPSInstruction* subuIns = newMipsInstruction(MIPS__SUBU, $zero, rd, rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
                    addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], subuIns);
                    MIPSInstruction* srlIns = newMipsInstruction(MIPS__SRL, MIPSINS_NO_rs, rs, rd, MIPSINS_NO_imm, MIPSINS_NO_offset, i, NULL);
                    addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], srlIns);
                    // 更新虚拟寄存器
                    flushWastedReg(vRegNum1);
                    if (vRegNum2 != -1) flushWastedReg(vRegNum2);
                    if (vRegNum3 != -1) flushWastedReg(vRegNum3);
                    return;
                } 
                //if (opCode == LLVM__DIV && pos == 0) exit(1);
            }


            //if (imm == 0 && opCode != LLVM__MUL) imm = 1;  // 不能除0；
            MIPSInstruction* liIns = newMipsInstruction(MIPS__LI, $v1, MIPSINS_NO_rt, MIPSINS_NO_rd, imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
            addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], liIns);
            rt = $v1; 
            if (pos == 0) {int temp = rs; rs = rt; rt = temp;}  // imm 在左边要交换
        }

              

        if (opCode == LLVM__MUL) mipsIns 
            = newMipsInstruction(MIPS__MULT, rs, rt, MIPSINS_NO_rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
        else mipsIns = newMipsInstruction(MIPS__DIV, rs, rt, MIPSINS_NO_rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], mipsIns);

        MIPSInstruction* mfIns;
        if (opCode == LLVM__REM) mfIns = newMipsInstruction(MIPS__MFHI, MIPSINS_NO_rs, MIPSINS_NO_rt, rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
        else mfIns = newMipsInstruction(MIPS__MFLO, MIPSINS_NO_rs, MIPSINS_NO_rt, rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], mfIns);
    }

    // 更新虚拟寄存器
    flushWastedReg(vRegNum1);
    if (vRegNum2 != -1) flushWastedReg(vRegNum2);
    if (vRegNum3 != -1) flushWastedReg(vRegNum3);
}


void icmpInsToMipsIns(Instruction* ins) {
    int imm, rs = -1, rt = -1, rd = getPhysRegNum(ins->value_Index[0], 0, 0); 
    int vRegNum1 = ins->value_Index[0], vRegNum2 = -1, vRegNum3 = -1;
    
    MIPSInstruction* mipsIns;
    int cond = ins->cond;

    if (ins->value_Source[1] == SOURCE_CONSTNUM && ins->value_Source[2] == SOURCE_CONSTNUM) {   // 两个都是常数
        int l = ins->value_Index[1], r = ins->value_Index[2];
        if (cond == LLVM__EQ) imm = (l == r); else if (cond == LLVM__NE) imm = (l != r);
        else if (cond == LLVM__SGT) imm = (l > r); else if (cond == LLVM__SGE) imm = (l >= r);
        else if (cond == LLVM__SLT) imm = (l < r); else if (cond == LLVM__SLE) imm = (l <= r);
        else printf("LLVM_ICMP unknow cond type:%d\n", cond);
        // 直接 li rd, imm
        mipsIns = newMipsInstruction(MIPS__LI, rd, MIPSINS_NO_rt, MIPSINS_NO_rd, imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], mipsIns);

        flushWastedReg(vRegNum1);
        return;
    }

    if (ins->value_Source[1] == SOURCE_CONSTNUM) {
        rs = getPhysRegNum(ins->value_Index[2], 1, 0); imm = ins->value_Index[1]; vRegNum3 = ins->value_Index[2]; }
    else if (ins->value_Source[2] == SOURCE_CONSTNUM) {
        rs = getPhysRegNum(ins->value_Index[1], 1, 0); imm = ins->value_Index[2]; vRegNum2 = ins->value_Index[1]; }
    else { if(ins->value_Source[1] != SOURCE_LOCAL ||ins->value_Source[2] != SOURCE_LOCAL) exit(1);
        rs = getPhysRegNum(ins->value_Index[1], 1, 0); rt = getPhysRegNum(ins->value_Index[2], 1, 0);
        vRegNum2 = ins->value_Index[1]; vRegNum3 = ins->value_Index[2]; }
        
    int mipsOpCode;
    if (cond == LLVM__EQ) mipsOpCode = MIPS__SEQ; else if (cond == LLVM__NE) mipsOpCode = MIPS__SNE;
    else if (cond == LLVM__SGT) mipsOpCode = MIPS__SGT; else if (cond == LLVM__SGE) mipsOpCode = MIPS__SGE;
    else if (cond == LLVM__SLT) mipsOpCode = MIPS__SLT; else if (cond == LLVM__SLE) mipsOpCode = MIPS__SLE;
    else printf("LLVM_ICMP unknow cond type:%d\n", cond);

    if (rt == -1) { // imm
        if (imm < -32760 || imm > 32760) {  // imm 超过16位
            MIPSInstruction* liIns  // 用 li
                = newMipsInstruction(MIPS__LI, $a0, MIPSINS_NO_rt, MIPSINS_NO_rd, imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
            addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], liIns);
            mipsIns = newMipsInstruction(mipsOpCode, rs, $a0, rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL); 
        } else { 
            if (mipsOpCode == MIPS__SLT) mipsOpCode = MIPS__SLTI; 
            mipsIns = newMipsInstruction(mipsOpCode, rs, MIPSINS_NO_rt, rd, imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL); 
        }
    } else mipsIns = newMipsInstruction(mipsOpCode, rs, rt, rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL); 
    addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], mipsIns);  

    // 更新虚拟寄存器
    flushWastedReg(vRegNum1);
    if (vRegNum2 != -1) flushWastedReg(vRegNum2);
    if (vRegNum3 != -1) flushWastedReg(vRegNum3);
}


void callInsToMipsIns(Instruction* ins) { // %result = call [ret attrs] <type> <function>(<argument list>)
    if (ins->value_Source[1] == SOURCE_DECLARE) { declareInsToMipsIns(ins); return;}   // 先处理库函数
    
    int callRegs[256], swRegs[256], lwRegs[256];
    int callSize = 0, swSize = 0, lwSize = 0;


    int offset$sp = 0;  // $sp 的偏移
    MIPSInstruction* addiuIns;
    // 保存寄存器
    int restoreRegs[FREEREGSIZE], restoreRegsSize;
    restoreRegsSize = getRestoreRegs(restoreRegs);
    int offset = restoreRegsSize * 4;
    offset$sp += offset;
    if (restoreRegsSize) {
        addiuIns = // addiu $sp, $sp, -offset
            newMipsInstruction(MIPS__ADDIU, $sp, MIPSINS_NO_rt, $sp, -offset, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], addiuIns); 
        for (int i = 0; i < restoreRegsSize; i++) {
            swRegs[swSize++] = mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx]->instructionsSize;

            MIPSInstruction* swIns = // sw $phys, [4*i]($sp)
                newMipsInstruction(MIPS__SW, $sp, restoreRegs[i], MIPSINS_NO_rd, MIPSINS_NO_imm, 4 * i, MIPSINS_NO_s, NULL);
            addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], swIns); 
        }
    }

    // 传参
    int aramsSize = ins->valuesSize - 2; // 参数全通过栈来传输
    int aramReg[aramsSize + 1];
    offset$sp += 4 * aramsSize;
    if (aramsSize) {    // 没有就不传
        addiuIns = // addiu $sp, $sp, -offset
            newMipsInstruction(MIPS__ADDIU, $sp, MIPSINS_NO_rt, $sp, -4 * aramsSize, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], addiuIns); 
    }
    
    for (int i = 0; i < aramsSize; i++) {
        int rt = -1, vRegNum = -1, imm = 0;
        if (ins->value_Source[2 + i] == SOURCE_CONSTNUM) {  // 常数要先存
            imm = ins->value_Index[2 + i];
            MIPSInstruction* liIns = // li $v1, imm
                newMipsInstruction(MIPS__LI, $v1, MIPSINS_NO_rt, MIPSINS_NO_rd, imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
            addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], liIns);
            rt = $v1; }
        else { 
            rt = getPhysRegNum(ins->value_Index[2 + i], 1, offset$sp);  // 这里要带偏移、不然就乱了
            vRegNum = ins->value_Index[2 + i]; }
        MIPSInstruction* swIns = // sw $phys, [4*i]($sp)
            newMipsInstruction(MIPS__SW, $sp, rt, MIPSINS_NO_rd, MIPSINS_NO_imm, 4 * (aramsSize - 1 - i), MIPSINS_NO_s, NULL);
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], swIns);

        callRegs[callSize++] = rt;
        aramReg[i] = rt;
        if (vRegNum != -1) flushWastedReg(vRegNum);        
    }


    // 调用 jal
    char* original = valueToString(ins, 1); char* label = original + 1;  // 去掉第一个@
    MIPSInstruction* jalIns 
            = newMipsInstruction(MIPS__JAL, MIPSINS_NO_rs, MIPSINS_NO_rt, MIPSINS_NO_rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, label); 
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], jalIns); 


    // 恢复参数占用的空间和寄存器
    for (int i = aramsSize - 1; i >= 0; i--) {
        int rt = aramReg[i];
        if (rt == $v1) continue; // 常数参数不用恢复
        MIPSInstruction* lwIns = // lw $phys, [4*i]($sp)
            newMipsInstruction(MIPS__LW, $sp, rt, MIPSINS_NO_rd, MIPSINS_NO_imm, 4 * (aramsSize - 1 - i), MIPSINS_NO_s, NULL);
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], lwIns);
    }
    if (aramsSize) {
        addiuIns = // addiu $sp, $sp, offset
            newMipsInstruction(MIPS__ADDIU, $sp, MIPSINS_NO_rt, $sp, 4 * aramsSize, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);    
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], addiuIns);
    }
    // 恢复寄存器
    for (int i = restoreRegsSize - 1; i >= 0 ; i--) {
        lwRegs[lwSize++] = mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx]->instructionsSize;
        MIPSInstruction* lwIns = // lw $phys, [4*i]($sp)
            newMipsInstruction(MIPS__LW, $sp, restoreRegs[i], MIPSINS_NO_rd, MIPSINS_NO_imm, 4 * i, MIPSINS_NO_s, NULL);
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], lwIns); 
    }
    if (restoreRegsSize) {
        addiuIns = // addiu $sp, $sp, offset
            newMipsInstruction(MIPS__ADDIU, $sp, MIPSINS_NO_rt, $sp, offset, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], addiuIns); 
    }


    for (int i = 0; enableBackendCleanup && i < swSize; i++) {
        for (int j = 0; j < callSize; j++) {
            if (callRegs[j] == mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx]->instructions[swRegs[i]]->rt) {
                mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx]->instructions[swRegs[i]] = NULL;
                compilerMetrics.elidedCallSaves++;
                break;
            }
        }
    }

    for (int i = 0; enableBackendCleanup && i < lwSize; i++) {
        for (int j = 0; j < callSize; j++) {
            if (callRegs[j] == mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx]->instructions[lwRegs[i]]->rt) {
                mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx]->instructions[lwRegs[i]] = NULL;
                compilerMetrics.elidedCallRestores++;
                break;
            }
        }
    }


    // 获取返回值
    if (ins->value_Index[0] != -1) {    // 有返回值
        int vRegNum = ins->value_Index[0], rd = getPhysRegNum(ins->value_Index[0], 0, 0);
        MIPSInstruction* addiIns 
            = newMipsInstruction(MIPS__ADDI, $v0, MIPSINS_NO_rt, rd, 0, MIPSINS_NO_offset, MIPSINS_NO_s, NULL); 
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], addiIns); 
        flushWastedReg(vRegNum);
    }
}


void declareInsToMipsIns(Instruction* ins) {
    if (ins->value_Index[1] == 0) { // %result = call type getint()
        int rd = getPhysRegNum(ins->value_Index[0], 0, 0);
        int vRegNum = ins->value_Index[0];

        MIPSInstruction* liIns 
            = newMipsInstruction(MIPS__LI, $v0, MIPSINS_NO_rt, MIPSINS_NO_rd, 5, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], liIns); 
        MIPSInstruction* syscallIns 
            = newMipsInstruction(MIPS__SYSCALL, MIPSINS_NO_rs, MIPSINS_NO_rt, MIPSINS_NO_rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], syscallIns); 
        MIPSInstruction* adduIns 
            = newMipsInstruction(MIPS__ADDU, $v0, $zero, rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], adduIns); 

        flushWastedReg(vRegNum);

    } else if (ins->value_Index[1] == 1) {  // putint(i32 %r)
        int rs = -1, vRegNum = -1, imm = -1;
        if (ins->value_Source[2] == SOURCE_CONSTNUM) { imm = ins->value_Index[2]; }
        else { 
            rs = getPhysRegNum(ins->value_Index[2], 1, 0); vRegNum = ins->value_Index[2]; }

        MIPSInstruction* liIns 
            = newMipsInstruction(MIPS__LI, $v0, MIPSINS_NO_rt, MIPSINS_NO_rd, 1, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], liIns);

        if (rs == -1) { // 常数的情况
            MIPSInstruction* li$a0Ins 
                = newMipsInstruction(MIPS__LI, $a0, MIPSINS_NO_rt, MIPSINS_NO_rd, imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
            addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], li$a0Ins);
        } else {    // 变量的情况
            MIPSInstruction* adduIns 
                = newMipsInstruction(MIPS__ADDU, rs, $zero, $a0, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
            addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], adduIns);
        }

        MIPSInstruction* syscallIns 
            = newMipsInstruction(MIPS__SYSCALL, MIPSINS_NO_rs, MIPSINS_NO_rt, MIPSINS_NO_rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], syscallIns); 
        
        if (vRegNum != -1) flushWastedReg(vRegNum);

    } else if (ins->value_Index[1] == 3) {  // putstr()
        // 要先从前一条指令获取字符串地址
        /*
        Instruction* lastIns = mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx]->midEndBlock->instructions[instructionIdx - 1];
        if (lastIns->opCode != LLVM__GETELEMENTPTR) printf("pustr should follow by GETELEMENTPTR\n");

        char* original = valueToString(lastIns, 1); char* label = original + 1;  // 去掉第一个@
        MIPSInstruction* laIns 
            = newMipsInstruction(MIPS__LA, $a0, MIPSINS_NO_rt, MIPSINS_NO_rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, label);
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], laIns);*/
        int vRegNum = ins->value_Index[2], phyReg = getPhysRegNum(vRegNum, 1, 0);
        MIPSInstruction* adduIns 
            = newMipsInstruction(MIPS__ADDU, phyReg, $zero, $a0, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], adduIns);
        MIPSInstruction* liIns 
            = newMipsInstruction(MIPS__LI, $v0, MIPSINS_NO_rt, MIPSINS_NO_rd, 4, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], liIns);
        MIPSInstruction* syscallIns 
            = newMipsInstruction(MIPS__SYSCALL, MIPSINS_NO_rs, MIPSINS_NO_rt, MIPSINS_NO_rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], syscallIns); 

        /*int vRegNumLast = lastIns->value_Index[0], vRegNumNow = ins->value_Index[2];
        if (vRegNumLast != vRegNumNow) printf("they should be the same!\n");
        flushWastedReg(vRegNumLast);*/
        flushWastedReg(ins->value_Index[2]);
    }
}


void memInsToMipsIns(Instruction* ins) {
    int opCode = ins->opCode;
    
    if (opCode == LLVM__LOAD) { // lw | %result = load <type>, <type>* <ptr>
        int rs = -1, rt = getPhysRegNum(ins->value_Index[0], 0, 0);
        int vregNum1 = ins->value_Index[0], vregNum2 = -1;
        int offset = -1;

        if (ins->value_Source[1] != SOURCE_LOCAL) { // 全局变量(需要通过la和lw来读值)
            char* original = valueToString(ins, 1); char* label = original + 1;  // 去掉第一个@
            MIPSInstruction* laIns 
                = newMipsInstruction(MIPS__LA, $v1, MIPSINS_NO_rt, MIPSINS_NO_rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, label);
            addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], laIns);
            rs = $v1, offset = 0;

        } else {    // 局部变量、先检查是否有物理寄存器(有则不用lw，直接获取那个寄存器的值即可、否则应该在栈上)
            vregNum2 = ins->value_Index[1];
            VirtReg* vReg = mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->virtRegs[vregNum2];
            if (vReg->physRegNum >= 0) { // 有物理寄存器 里面是地址值)
                rs = vReg->physRegNum; offset = 0;
            } else if (vReg->physRegNum == ON_STACK) {  // 在栈上
                rs = $sp; offset = vReg->offset;  
            } else printf("lw how can you be not used! vRegNum:%d\n", vregNum2);
        }

        MIPSInstruction* mipsIns 
            = newMipsInstruction(MIPS__LW, rs, rt, MIPSINS_NO_rd, MIPSINS_NO_imm, offset, MIPSINS_NO_s, NULL);
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], mipsIns);

        flushWastedReg(vregNum1);
        if (vregNum2 != -1) flushWastedReg(vregNum2);    

    } else if (opCode == LLVM__STORE) { // sw | store <type> <value>, <type>* <ptr>
        int rs = -1, rt = -1, imm = -1;
        int vregNum1 = -1, vregNum2 = -1;
        int offset = -1;
        // <value>
        if (ins->value_Source[0] == SOURCE_CONSTNUM) {  // 存常数
            imm = ins->value_Index[0];
            MIPSInstruction* liIns 
                = newMipsInstruction(MIPS__LI, $v1, MIPSINS_NO_rt, MIPSINS_NO_rd, imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
            addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], liIns);
            rt = $v1;
        } else { rt = getPhysRegNum(ins->value_Index[0], 1, 0); vregNum1 = ins->value_Index[0]; }

        // <ptr>
        if (ins->value_Source[1] != SOURCE_LOCAL) { // 全局变量或静态变量
            char* original = valueToString(ins, 1); char* label = original + 1;  // 去掉第一个@
            MIPSInstruction* laIns 
                = newMipsInstruction(MIPS__LA, $k1, MIPSINS_NO_rt, MIPSINS_NO_rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, label);
            addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], laIns);
            rs = $k1; offset = 0;

        } else { // 局部变量、先检查是否有物理寄存器(有则不用sw，直接存到那个寄存器即可、否则应该在栈上)
            vregNum2 = ins->value_Index[1];
            VirtReg* vReg = mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->virtRegs[vregNum2];

            if (vReg->physRegNum >= 0) { // 有物理寄存器 (里面是地址)
                rs = vReg->physRegNum; offset = 0;
            } else if (vReg->physRegNum == ON_STACK) {  // 在栈上
                rs = $sp; offset = vReg->offset;  
            } else printf("sw how can you be not used! vRegNum:%d\n", vregNum2);              
        }

        MIPSInstruction* mipsIns 
            = newMipsInstruction(MIPS__SW, rs, rt, MIPSINS_NO_rd, MIPSINS_NO_imm, offset, MIPSINS_NO_s, NULL); 
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], mipsIns);

        if (vregNum1 != -1) flushWastedReg(vregNum1);
        if (vregNum2 != -1) flushWastedReg(vregNum2);

    } else { // opCode == LLVM__ALLOCA    
        // 不用分配指令(只需要给他分配个偏移即可)
        int size = ins->type_Size[0] * MIPS_WORD;
        int offset = allocaOffset(size);
        int vRegNum = ins->value_Index[0];
        mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->virtRegs[vRegNum]->offset = offset;
        mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->virtRegs[vRegNum]->physRegNum = ON_STACK; //显示在栈上
        if (ins->type_Type[0] == LLVM__I32_ARRAY)   // 数组不能变
            mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->virtRegs[vRegNum]->isConst = 1;

        flushWastedReg(vRegNum);    // 但是还是要减少引用次数
    }
}


void getElementptrInsToMipsIns(Instruction* ins) {
    if (ins->typesSize == 4 && ins->type_Type[3] == LLVM__I64) {
        int rd = getPhysRegNum(ins->value_Index[0], 0, 0);
        char* original = valueToString(ins, 1); char* label = original + 1;  // 去掉第一个@
        MIPSInstruction* laIns 
            = newMipsInstruction(MIPS__LA, rd, MIPSINS_NO_rt, MIPSINS_NO_rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, label);
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], laIns);
        flushWastedReg(ins->value_Index[0]);
        return;  // 这是字符串的，跟函数调用一起处理
    }
    if (ins->valuesSize == 4) { // 两个索引、更常见的形式   %6 = getelementptr [12 x i8], [12 x i8]* @.str.6, i64 0, i64 0
        int rs = -1, rt = -1, rd = getPhysRegNum(ins->value_Index[0], 0, 0), imm;
        int vregNum1 = ins->value_Index[0], vregNum2 = -1, vregNum4 = -1;

        if (ins->value_Source[1] == SOURCE_LOCAL) { // 局部数组
            rs = getPhysRegNum(ins->value_Index[1], 0, 0);
            vregNum2 = ins->value_Index[1];
            int offset = mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->virtRegs[vregNum2]->offset;
            MIPSInstruction* addiuIns 
                = newMipsInstruction(MIPS__ADDIU, $sp, MIPSINS_NO_rt, rs, offset, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
            addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], addiuIns);
        } else { // 全局的 la
            char* original = valueToString(ins, 1); char* label = original + 1;  // 去掉第一个@
            MIPSInstruction* laIns 
                = newMipsInstruction(MIPS__LA, $v1, MIPSINS_NO_rt, MIPSINS_NO_rd, MIPSINS_NO_offset, MIPSINS_NO_offset, MIPSINS_NO_s, label);
            addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], laIns);
            rs = $v1;
        }

        if (ins->value_Source[3] == SOURCE_CONSTNUM) { imm = ins->value_Index[3]; }
        else {
            vregNum4 = ins->value_Index[3]; rt = getPhysRegNum(ins->value_Index[3], 1, 0);
            MIPSInstruction* sllIns     // 通过sll指令获得偏移
                = newMipsInstruction(MIPS__SLL, MIPSINS_NO_rs, rt, $k1, MIPSINS_NO_imm, MIPSINS_NO_offset, 2, NULL);
            addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], sllIns);
            rt = $k1;
        }

        MIPSInstruction* mipsIns;
        if (vregNum4 == -1) { // 索引是常数
            if (imm * 4 < -32760 || imm * 4 > 32760) {  // imm 超过16位
                    // 用 li + add 代替 addi
                    MIPSInstruction* liIns = newMipsInstruction(MIPS__LI, $a0, MIPSINS_NO_rt, MIPSINS_NO_rd, imm * 4, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
                    addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], liIns);
                    mipsIns = newMipsInstruction(MIPS__ADDU, rs, $a0, rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
                } else mipsIns = newMipsInstruction(MIPS__ADDI, rs, MIPSINS_NO_rt, rd, imm * 4, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
        } else mipsIns = newMipsInstruction(MIPS__ADDU, rs, rt, rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], mipsIns);

        flushWastedReg(vregNum1);
        if (vregNum2 != -1) flushWastedReg(vregNum2);
        if (vregNum4 != -1) flushWastedReg(vregNum4);

    /*=================================================================*/
    } else { // 一个索引    %r = getelementptr i32, i32* %0, i32 %idx
        int rs = getPhysRegNum(ins->value_Index[1], 1, -1), rt = -1, rd = getPhysRegNum(ins->value_Index[0], 0, 0), imm = -1;
        int vregNum1 = ins->value_Index[0], vregNum2 = ins->value_Index[1], vregNum3 = -1;
        if (ins->value_Source[2] == SOURCE_CONSTNUM) {imm = ins->value_Index[2]; }
        else { // 索引是一个寄存器
            vregNum3 = ins->value_Index[2]; rt = getPhysRegNum(ins->value_Index[2], 1, 0);
            MIPSInstruction* sllIns     // 通过sll指令获得偏移
                = newMipsInstruction(MIPS__SLL, MIPSINS_NO_rs, rt, $v1, MIPSINS_NO_imm, MIPSINS_NO_offset, 2, NULL);
            addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], sllIns);
        }

        MIPSInstruction* mipsIns;
        if (vregNum3 == -1) { // 索引是常数
            if (imm * 4 < -32760 || imm * 4 > 32760) {  // imm 超过16位
                // 用 li + add 代替 addi
                MIPSInstruction* liIns = newMipsInstruction(MIPS__LI, $k1, MIPSINS_NO_rt, MIPSINS_NO_rd, imm * 4, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
                addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], liIns);
                mipsIns = newMipsInstruction(MIPS__ADDU, rs, $k1, rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
            } else mipsIns = newMipsInstruction(MIPS__ADDI, rs, MIPSINS_NO_rt, rd, imm * 4, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
        } else mipsIns = newMipsInstruction(MIPS__ADDU, rs, $v1, rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
        
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], mipsIns);

        flushWastedReg(vregNum1);
        flushWastedReg(vregNum2);
        if (vregNum3 != -1) flushWastedReg(vregNum3);
    }
}


void brInsToMipsIns(Instruction* ins) {
    MIPSInstruction* mipsIns;
    if (ins->valuesSize == 1) { // 无条件跳转

        // 完成 phi 的 moves 指令
        if (ins->modifier && optimizationLevel_midend >= OPTIMIZATION_LEVEL_BASIC) {
            for (int i = 0; i < ins->modifier; i++) {// 只需新增一堆 move 指令即可
                if (ins->value_Source[2 + 2 * i] == -1) continue;
                MovesToMipsIns(ins->value_Index[1 + 2 * i], ins->value_Source[2 + 2 * i], ins->value_Index[2 + 2 * i]);
            }
           // 改用 sw
        }

        char* label = malloc(192 * sizeof(char));
        sprintf(label, "%s_label%d", mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->funcName, ins->value_Index[0]);

        mipsIns = newMipsInstruction(MIPS__J, MIPSINS_NO_rs, MIPSINS_NO_rt, MIPSINS_NO_rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, label);
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], mipsIns);
    } 
    else { // 条件跳转 beq + j
        int rs = -1, vRegNum = -1, iftrueLabelNum, iffalseLabelNum;
        char* iffalseLabel = malloc(192 * sizeof(char));
        MIPSInstruction* beqIns = NULL;

        if (ins->value_Source[0] == SOURCE_CONSTNUM) {  // 见鬼怎么会有常数
            iftrueLabelNum = (ins->value_Index[0] != 0) ? ins->value_Index[1] : ins->value_Index[2];  // 此时跳转的标签已经固定
            iffalseLabelNum = (ins->value_Index[0] != 0) ? ins->value_Index[2] : ins->value_Index[1];
        } else {
            rs = getPhysRegNum(ins->value_Index[0], 1, 0);  vRegNum = ins->value_Index[0];
            iftrueLabelNum = ins->value_Index[1];
            iffalseLabelNum = ins->value_Index[2];
            sprintf(iffalseLabel, "%s_label%d", mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->funcName, iffalseLabelNum);

            beqIns = newMipsInstruction(MIPS__BEQ, rs, $zero, MIPSINS_NO_rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, iffalseLabel);
            addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], beqIns);
            
        }

        // 完成 phi 的 moves 指令   (iftrueLabel 部分)
        if (ins->modifier && optimizationLevel_midend >= OPTIMIZATION_LEVEL_BASIC) {
            for (int i = 0; i < ins->modifier; i++) {
                if (ins->value_Index[5 + 3 * i] != iftrueLabelNum) continue;
                if (ins->value_Source[4 + 3 * i] == -1) continue;
                MovesToMipsIns(ins->value_Index[3 + 3 * i], ins->value_Source[4 + 3 * i], ins->value_Index[4 + 3 * i]);
            }
        }


        char* iftrueLabel = malloc(192 * sizeof(char));
        sprintf(iftrueLabel, "%s_label%d", mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->funcName, iftrueLabelNum);

        mipsIns = newMipsInstruction(MIPS__J, MIPSINS_NO_rs, MIPSINS_NO_rt, MIPSINS_NO_rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, iftrueLabel);
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], mipsIns);
        
        
        // 完成 phi 的 moves 指令   (iffalseLabel 部分)
        if (ins->modifier && optimizationLevel_midend >= OPTIMIZATION_LEVEL_BASIC) {
            if (beqIns != NULL) {   // 条件不恒真或恒假
                // 先看看有多少要moves，没有就不生成了
                int count = 0;
                for (int i = 0; i < ins->modifier; i++) 
                    if (ins->value_Index[5 + 3 * i] == iffalseLabelNum && ins->value_Source[4 + 3 * i] != -1) 
                        count++;
                if (count != 0) {
                    // 修改 beq 指令部分的标签
                    char* PhiLabel = malloc(192 * sizeof(char));
                    int fromLabelNum = mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx]->midEndBlock->labelNum;
                    sprintf(PhiLabel, "%s_phi_from%d", iffalseLabel, fromLabelNum);
                    strcpy(beqIns->label, PhiLabel);
                    // 加标签
                    MIPSInstruction* labelIns = newMipsInstruction(MIPS__LABEL, MIPSINS_NO_rs, MIPSINS_NO_rt, MIPSINS_NO_rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, PhiLabel);
                    addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], labelIns);
                    // 处理 moves
                    for (int i = 0; i < ins->modifier; i++) {
                        if (ins->value_Index[5 + 3 * i] != iffalseLabelNum) continue;
                        MovesToMipsIns(ins->value_Index[3 + 3 * i], ins->value_Source[4 + 3 * i], ins->value_Index[4 + 3 * i]);
                    }
                    // 新增跳转指令
                    MIPSInstruction* jIns = newMipsInstruction(MIPS__J, MIPSINS_NO_rs, MIPSINS_NO_rt, MIPSINS_NO_rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, iffalseLabel);
                    addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], jIns);
                } 
            } else { // 条件恒真或恒假 也需要 flush
                for (int i = 0; i < ins->modifier; i++) {
                    if (ins->value_Index[5 + 3 * i] != iffalseLabelNum) continue;
                    flushWastedReg(ins->value_Index[3 + 3 * i]);
                    if (ins->value_Source[4 + 3 * i] == SOURCE_LOCAL) flushWastedReg(ins->value_Index[4 + 3 * i]);
                }
            } 
        }

        // flush
        if (vRegNum != -1) flushWastedReg(vRegNum);       
    }
}


void retInsToMipsIns(Instruction* ins) {
    if (ins->valuesSize == 1) { // 有返回值
        MIPSInstruction* mipsIns;
        int vRegNum = -1;
        if (ins->value_Source[0] == SOURCE_CONSTNUM) mipsIns =
            newMipsInstruction(MIPS__LI, $v0, MIPSINS_NO_rt, MIPSINS_NO_rd, ins->value_Index[0], MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
        else {
            int rs = getPhysRegNum(ins->value_Index[0], 1, 0);
            vRegNum = ins->value_Index[0];
            mipsIns = newMipsInstruction(MIPS__ADDU, rs, $zero, $v0, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL); }

        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], mipsIns); 
        if (vRegNum != -1) flushWastedReg(vRegNum);
    }
    char* label = malloc(strlen(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->funcName) + 16);  // 跳转到函数尾声
    sprintf(label, "%s_tail", mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->funcName);
    MIPSInstruction* jToTailIns 
        = newMipsInstruction(MIPS__J, MIPSINS_NO_rs, MIPSINS_NO_rt, MIPSINS_NO_rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, label);
    addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], jToTailIns);
}


void zextInsToMipsIns(Instruction* ins) {  // 实际上就是一个赋值
    int rs = -1, rd = getPhysRegNum(ins->value_Index[0], 0, 0), imm = -1;
    int vRegNum1 = ins->value_Index[0], vRegNum2 = -1;
    if (ins->value_Source[1] == SOURCE_CONSTNUM) { imm = ins->value_Index[1]; }
    else { rs = getPhysRegNum(ins->value_Index[1], 1, 0); vRegNum2 = ins->value_Index[1]; }

    MIPSInstruction* mipsIns;
    if (rs == -1) mipsIns = newMipsInstruction(MIPS__ADDI, $zero, MIPSINS_NO_rt, rd, imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
    else mipsIns = newMipsInstruction(MIPS__ADDU, rs, $zero, rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
    addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], mipsIns);

    flushWastedReg(vRegNum1);
    if (vRegNum2 != -1) flushWastedReg(vRegNum2);
}


int allocaOffset(int size) { // 分配栈帧
    size = (size + 3) & ~3; // 对齐到 4 字节边界
    // 分配空间
    int offset = mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->spillOffset;
    if (offset >= mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->frameSize) {
        printf("frame full!\n"); return 0; }
    mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->spillOffset += size;
    return offset;  // 返回相对于 $sp 的偏移
}


void MovesToMipsIns(int dst, int srcSource, int srcIndex) { // 只有消 phi 的时候使用 (改用sw)
    int rt = -1;
    VirtReg* vReg = mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->virtRegs[dst];
    if (vReg->offset == -1) vReg->offset = allocaOffset(MIPS_WORD);

    if (srcSource == SOURCE_LOCAL) {        // move dst, src
        rt = getPhysRegNum(srcIndex, 1, 0);
    } else if (srcSource == SOURCE_CONSTNUM) {
        MIPSInstruction* liIns = newMipsInstruction(MIPS__LI, $v1, MIPSINS_NO_rt, MIPSINS_NO_rd, srcIndex, MIPSINS_NO_offset, MIPSINS_NO_s, NULL);
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], liIns);
        rt = $v1;
    } else if (srcSource == SOURCE_GLOBAL || srcSource == SOURCE_STATIC) { // 需要 la 和 lw
        Instruction* ins = malloc(sizeof(Instruction)); ins->value_Source[0] = srcSource; ins->value_Index[0] = srcIndex;
        char* original = valueToString(ins, 1); char* label = original + 1;  free(ins);
        MIPSInstruction* laIns 
            = newMipsInstruction(MIPS__LA, $v1, MIPSINS_NO_rt, MIPSINS_NO_rd, MIPSINS_NO_imm, MIPSINS_NO_offset, MIPSINS_NO_s, label);
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], laIns);

        MIPSInstruction* mipsIns 
            = newMipsInstruction(MIPS__LW, $v1, $v1, MIPSINS_NO_rd, MIPSINS_NO_imm, 0, MIPSINS_NO_s, NULL);
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], mipsIns);  
        rt = $v1;
    } else if (srcSource == -1) ;
     else printf("unknown srcSource:%d\n", srcSource);

    if (rt != -1) {
        MIPSInstruction* mipsIns 
            = newMipsInstruction(MIPS__SW, $sp, rt, MIPSINS_NO_rd, MIPSINS_NO_imm, vReg->offset, MIPSINS_NO_s, NULL);
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], mipsIns);  
    }
    // 可以单独flush
    flushWastedReg(dst); 
    if (srcSource == SOURCE_LOCAL) flushWastedReg(srcIndex);
}


void phiInsToMipsIns(Instruction* ins) {    // 每条 phi 都加一条 lw
    int vregNum = ins->value_Index[0], rd = getPhysRegNum(vregNum, 0, 0); // 自己load
    VirtReg* vReg = mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->virtRegs[vregNum];
    if (vReg->offset == -1) vReg->offset = allocaOffset(MIPS_WORD); // 没有栈先分配

    MIPSInstruction* mipsIns 
        = newMipsInstruction(MIPS__LW, $sp, rd, MIPSINS_NO_rd, MIPSINS_NO_imm, vReg->offset, MIPSINS_NO_s, NULL);
    addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], mipsIns); 

    flushWastedReg(vregNum);
}
