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

void initialData() {

}

void initialRoData() {

}


void initialText() {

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

void addMIPSVar(MIPSVar* var, MIPSVar** target, int* targetSize, int* targetCapacity) {
    if ((*targetSize) >= (*targetCapacity)) {
        (*targetCapacity) *= 2;
        target = realloc(target, (*targetCapacity) * sizeof(MIPSVar*));
        if (target == NULL) printf("target Memory allocation failed!\n");
    } 
    target[(*targetSize)++] = var;
}
