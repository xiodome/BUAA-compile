#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include"../global.h"

/*-------------------------------------------Data段和RoData段-------------------------------------------*/
char* MIPSVarToString(MIPSVar* var) {
    // 特判超大数组 (用 .space)
    if (var->varSize > 10000000) {
        int tempSize = strlen(var->varName) + 64;
        char* temp = malloc(tempSize * sizeof(char));
        sprintf(temp, "%s: .space %d", var->varName, var->varSize * 4);
        return temp;
    }

    int tempSize = strlen(var->varName) + (12 * var->varSize) + 16;
    char* temp = malloc(tempSize * sizeof(char));
    sprintf(temp, "%s: .word %d", var->varName, var->value[0]);
    int isAllSame = 1;

    if (var->isAllZero && var->varSize > 2) { // 全零可以赋值
        char number[12] = {0};
        sprintf(number, ":%d", var->varSize);
        strcat(temp, number);
    } else {
        for (int i = 1; i < var->varSize; i++) {
            if (var->value[i] != var->value[i - 1]) isAllSame = 0;
            char number[16] = {0};
            sprintf(number, ", %d", var->value[i]);
            strcat(temp, number);
        }
    }

    if (!var->isAllZero && isAllSame && var->varSize > 2) {    // 全部值都相同
        free(temp);
        temp = malloc(tempSize * sizeof(char));
        sprintf(temp, "%s: .word %d:%d", var->varName, var->value[0], var->varSize);
    }
    
    return temp;
}

char* MIPSStrConstToString(MIPSStrConst* str) {
    int tempSize = strlen(str->strConstName) + strlen(str->strConstContent) + 16;
    char* temp = malloc(tempSize * sizeof(char));
    sprintf(temp, "%s: .asciiz \"%s\"", str->strConstName, str->strConstContent);

    return temp;
}


/*-------------------------------------------Text段-------------------------------------------*/
static char reg_map[32][6] = { // 寄存器
    "$zero",
    "$at",
    "$v0", "$v1",
    "$a0", "$a1", "$a2", "$a3",
    "$t0", "$t1", "$t2", "$t3", "$t4", "$t5", "$t6", "$t7",
    "$s0", "$s1", "$s2", "$s3", "$s4", "$s5", "$s6", "$s7",
    "$t8", "$t9",
    "$k0", "$k1",
    "$gp", "$sp", "$fp", "$ra"
};

static char opCode_map[48][12] = { // 指令
    // 计算
    "add", "addu", "addi", "addiu", "sub", "subu",
    "mult", "div", "mfhi", "mflo",
    // 分支
    "beq", "bne",
    "bgez", "bgtz", "blez", "bltz",
    // 比较
    "slt", "slti", 
    "seq", "sne", "sle", "sgt", "sge",
    // 内存
    "lw", "sw",
    // 跳转
    "j", "jal", "jr",
    // 位运算
    "sll", "srl",
    // 逻辑运算
    "ori",
    // 其他
    "la", "li", "move", "syscall", "label"
};

#define MAXMIPSINSSIZE 192
char* MIPSInstructionToString(MIPSInstruction* ins) {
    int opCode = ins->opCode;
    char* string = malloc(MAXMIPSINSSIZE * sizeof(char));

    if (opCode >= MIPS__ADD && opCode <= MIPS__MFLO) calculateInsToString(ins, string);
    else if (opCode >= MIPS__BEQ && opCode <= MIPS__BLTZ) branchInsToString(ins, string);
    else if (opCode >= MIPS__SLT && opCode <= MIPS__SGE) cmpInsToString(ins, string);
    else if (opCode >= MIPS__LW && opCode <= MIPS__SW) memInsToString(ins, string);
    else if (opCode >= MIPS__J && opCode <= MIPS__JR) jumpInsToString(ins, string);
    else if (opCode >= MIPS__SLL && opCode <= MIPS__SRL) bitInsToString(ins, string);
    else if (opCode >= MIPS__ORI && opCode <= MIPS__ORI) logicInsToString(ins, string);
    else if (opCode >= MIPS__LA && opCode <= MIPS__LABEL) otherInsToString(ins, string);
    else printf("unknow mipsIns opCode:%d\n", opCode); 

    return string;
}

// "add", "addu", "addi", "addiu", "sub", "subu",
// "mult", "div", "mfhi", "mflo",
void calculateInsToString(MIPSInstruction* ins, char* string) {
    int opCode = ins->opCode;
    if (opCode == MIPS__ADD || opCode == MIPS__ADDU || opCode == MIPS__SUB || opCode == MIPS__SUBU) {
        sprintf(string, "%s %s, %s, %s", opCode_map[opCode], reg_map[ins->rd], reg_map[ins->rs], reg_map[ins->rt]);
    } else if (opCode == MIPS__ADDI || opCode == MIPS__ADDIU) {
        sprintf(string, "%s %s, %s, %d", opCode_map[opCode], reg_map[ins->rd], reg_map[ins->rs], ins->imm);
    } else if (opCode == MIPS__MULT || opCode == MIPS__DIV) {
        sprintf(string, "%s %s, %s", opCode_map[opCode], reg_map[ins->rs], reg_map[ins->rt]);
    } else if (opCode == MIPS__MFHI || opCode == MIPS__MFLO) { 
        sprintf(string, "%s %s", opCode_map[opCode], reg_map[ins->rd]);
    } else printf("unknow calculateIns opCode:%d\n", opCode);
}

// "beq", "bne",
// "bgez", "bgtz", "blez", "bltz",
void branchInsToString(MIPSInstruction* ins, char* string) {
    int opCode = ins->opCode;
    if (opCode == MIPS__BEQ || opCode == MIPS__BNE) {
        sprintf(string, "%s %s, %s, %s", opCode_map[opCode], reg_map[ins->rs], reg_map[ins->rt], ins->label);
    } else if (opCode == MIPS__BGEZ || opCode == MIPS__BGTZ || opCode == MIPS__BLEZ || opCode == MIPS__BLTZ) {
        sprintf(string, "%s %s, %s", opCode_map[opCode], reg_map[ins->rs], ins->label);
    } else printf("unknow branchIns opCode:%d\n", opCode);
}

// "slt", "slti", 
// "seq", "sne", "sle", "sgt", "sge",
void cmpInsToString(MIPSInstruction* ins, char* string) {
    int opCode = ins->opCode;
    if (ins->rt != MIPSINS_NO_rt) {  // 有rt
        sprintf(string, "%s %s, %s, %s", opCode_map[opCode], reg_map[ins->rd], reg_map[ins->rs], reg_map[ins->rt]);
    } else { // imm
        sprintf(string, "%s %s, %s, %d", opCode_map[opCode], reg_map[ins->rd], reg_map[ins->rs], ins->imm);
    }
}

// "lw", "sw",
void memInsToString(MIPSInstruction* ins, char* string) {
    int opCode = ins->opCode;
    if (opCode == MIPS__LW || opCode == MIPS__SW) {
        sprintf(string, "%s %s, %d(%s)", opCode_map[opCode], reg_map[ins->rt], ins->offset, reg_map[ins->rs]);
    } else printf("unknow memIns opCode:%d\n", opCode);
}

// "j", "jal", "jr"
void jumpInsToString(MIPSInstruction* ins, char* string) {
    int opCode = ins->opCode;
    if (opCode == MIPS__J || opCode == MIPS__JAL) {
        sprintf(string, "%s %s", opCode_map[opCode], ins->label);
    } else if (opCode == MIPS__JR) {
        sprintf(string, "%s %s", opCode_map[opCode], reg_map[ins->rs]);
    } else printf("unknow jumpIns opCode:%d\n", opCode);
}

// "sll", "srl"
void bitInsToString(MIPSInstruction* ins, char* string) {
    int opCode = ins->opCode;
    if (opCode == MIPS__SLL || opCode == MIPS__SRL) {
        sprintf(string, "%s %s, %s, %d", opCode_map[opCode], reg_map[ins->rd], reg_map[ins->rt], ins->s);
    } else printf("unknow bitIns opCode:%d\n", opCode);
}

// "ori",
void logicInsToString(MIPSInstruction* ins, char* string) {
    int opCode = ins->opCode;
    if (opCode == MIPS__ORI) {
        sprintf(string, "%s %s, %s, %d", opCode_map[opCode], reg_map[ins->rd], reg_map[ins->rs], ins->imm);
    } else printf("unknow logicIns opCode:%d\n", opCode);
}

// "la", "li", "move", "syscall", "label"
void otherInsToString(MIPSInstruction* ins, char* string) {
    int opCode = ins->opCode;
    if (opCode == MIPS__LA) {
        sprintf(string, "%s %s, %s", opCode_map[opCode], reg_map[ins->rs], ins->label);
    } else if (opCode == MIPS__LI) {
        sprintf(string, "%s %s, %d", opCode_map[opCode], reg_map[ins->rs], ins->imm);
    } else if (opCode == MIPS__MOVE) {
        sprintf(string, "%s %s, %s", opCode_map[opCode], reg_map[ins->rd], reg_map[ins->rs]);
    } else if (opCode == MIPS__SYSCALL) {
        sprintf(string, "%s", opCode_map[opCode]);
    } else if (opCode == MIPS__LABEL) {
        sprintf(string, "%s:", ins->label);
    } else printf("unknow otherIns opCode:%d\n", opCode);
}

