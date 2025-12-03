#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include"../global.h"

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