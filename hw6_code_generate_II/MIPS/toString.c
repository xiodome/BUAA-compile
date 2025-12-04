#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include"../global.h"

/*-------------------------------------------Data段和RoData段-------------------------------------------*/
char* MIPSVarToString(MIPSVar* var) {
    int tempSize = strlen(var->varName) + (12 * var->varSize) + 16;
    char* temp = malloc(tempSize * sizeof(char));
    sprintf(temp, "%s: .word %d", var->varName, var->value[0]);

    if (var->isAllZero && var->varSize > 2) { // 全零可以赋值
        char number[12] = {0};
        sprintf(number, ":%d", var->varSize);
        strcat(temp, number);
    } else {
        for (int i = 1; i < var->varSize; i++) {
            char number[12] = {0};
            sprintf(number, ", %d", var->value[i]);
            strcat(temp, number);
        }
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
static char MIPS_register_map[32][6] = { // 寄存器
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

char* MIPSInstructionToString(MIPSInstruction* ins) {
    int opCode = ins->opCode;
    char* temp = malloc(128 * sizeof(char));
    sprintf(temp, "%s not %s %d", MIPS_register_map[0], MIPS_register_map[31], opCode);
    return temp;
}