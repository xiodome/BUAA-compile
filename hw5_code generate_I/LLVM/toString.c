#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include"../global.h"

static char LLVM_TYPE_map[8][8] = {
    "i32" , // 0:LLVM__I32
    "i32*", // 1:LLVM__I32_PTR
    "i8",   // 2:LLVM__I8
    "i8*",  // 3:LLVM__I8_PTR
    "void"  // 4:LLVM_VOID
};

static char LLVM_MODIFIER_map[8][32] = {
    "dso_local",                    // 0:LLVM__dso_local
    "dso_local constant",           // 1:LLVM__dso_local__constant
    "dso_local global",             // 2:LLVM__dso_local__global
    "internal global",              // 3:LLVM__internal__global
    "private unnamed_addr constant" // 4:LLVM__private__unnamed_addr__constant
};

#define MAXTEMPSTRSIZE 16

#define MAXDECLARESTRINGSIZE 32

char* declareToString(int declareIdx) {
    Declare* declare = module->declares[declareIdx];
    char* string = malloc(MAXDECLARESTRINGSIZE * sizeof(char));
    memset(string, 0, MAXDECLARESTRINGSIZE);
    strcpy(string, "declare ");
    strcat(string, LLVM_MODIFIER_map[declare->declareModifier]);
    strcat(string, " ");
    strcat(string, LLVM_TYPE_map[declare->declareType]);
    strcat(string, " @");
    strcat(string, declare->declareName);
    strcat(string, "(");
    for (int i = 0; i < declare->declareAramsSize; i++) {
        strcat(string, LLVM_TYPE_map[declare->declareAramsType[i]]);
        if (i != declare->declareAramsSize - 1) strcat(string, ", ");
    }
    strcat(string, ")");

    strcat(string, " #1");

    return string;
}


#define MAXSTRINGCONSTSTRINGSIZE 256

char* stringConstToString(int stringConstIdx) {
    StringConst* stringConst = module->stringConsts[stringConstIdx];
    char* string = malloc(MAXSTRINGCONSTSTRINGSIZE * sizeof(char));
    memset(string, 0, MAXSTRINGCONSTSTRINGSIZE);
    char* tempStr = malloc(MAXTEMPSTRSIZE * sizeof(char)); 
    memset(tempStr, 0, MAXTEMPSTRSIZE);  
    strcpy(string, "@.str.");

    
    itoa(stringConst->stringNameCount, tempStr, 10); //序号
    strcat(string, tempStr);

    strcat(string, " = ");
    strcat(string, LLVM_MODIFIER_map[stringConst->stringModifier - 1]); // 转化成 i8
    strcat(string, " [");
    
    itoa(stringConst->stringSize, tempStr, 10); // 大小
    strcat(string, tempStr);
    
    strcat(string, " x ");
    strcat(string, LLVM_TYPE_map[stringConst->stringType]);
    strcat(string, "] c\"");

    strcat(string, strTrans(stringConst->string));

    strcat(string, "\"");

    free(tempStr);
    return string;
}

// 处理为输出的字符串(\n变\0A，末尾加\00)
char* strTrans(char* string) {
    int length = strlen(string);
    char* outString = malloc((length / 2 * 3 + 8) * sizeof(char)); // 全为\n的情况
    memset(outString, 0, length / 2 * 3 + 8);
    int outIdx = 0;
    for (int i = 0; i < length - 1; i++) {
        if (string[i] == '\\' && string[i + 1] == 'n') {
            outString[outIdx++] = '\\';
            outString[outIdx++] = '0';
            outString[outIdx++] = 'A';
            i++;
        } else {
            outString[outIdx++] = string[i];
        }
    }
    strcat(outString, "\\00");
    return outString;
}


#define MAXGLOBALVARSTRINGSIZE 256

char* globalVarToString(int globalVarIdx) {
    GlobalVar* globalVar = module->globalVars[globalVarIdx];
    char* string = malloc(MAXGLOBALVARSTRINGSIZE * sizeof(char));
    memset(string, 0, MAXGLOBALVARSTRINGSIZE);
    char* tempStr = malloc(MAXTEMPSTRSIZE * sizeof(char));
    memset(tempStr, 0, MAXTEMPSTRSIZE);
    strcpy(string, "@");
    strcat(string, globalVar->varName);
    strcat(string, " = ");
    strcat(string, LLVM_MODIFIER_map[globalVar->varModifier]);

    if (globalVar->varType == LLVM__I32) {
        strcat(string, " ");
        strcat(string, LLVM_TYPE_map[LLVM__I32]);
        strcat(string, " ");
        itoa(globalVar->values[0], tempStr, 10);
        strcat(string, tempStr);
    } else if (globalVar->varType == LLVM__I32_PTR) {
        strcat(string, " [");
        itoa(globalVar->valuesSize, tempStr, 10);
        strcat(string, tempStr);
        strcat(string, " x ");
        strcat(string, LLVM_TYPE_map[LLVM__I32]);
        strcat(string, "] [");
        for (int i = 0; i < globalVar->valuesSize; i++) {
            strcat(string, LLVM_TYPE_map[LLVM__I32]);
            strcat(string, " ");
            itoa(globalVar->values[i], tempStr, 10);
            strcat(string, tempStr);
            if (i != globalVar->valuesSize - 1) strcat(string, ", ");
        }
        strcat(string, "]");
    } else {
        printf("wrong globalVar LLVM_TYPE! globalVarIdx:%d\n", globalVarIdx);
    }
    free(tempStr);
    return string;
}


#define MAXSTATICVARSTRINGSIZE 256

char* staticVarToString(int staticVarIdx) {
    StaticVar* staticVar = module->staticVars[staticVarIdx];
    char* string = malloc(MAXSTATICVARSTRINGSIZE * sizeof(char));
    memset(string, 0, MAXSTATICVARSTRINGSIZE);
    char* tempStr = malloc(MAXTEMPSTRSIZE * sizeof(char));
    memset(tempStr, 0, MAXTEMPSTRSIZE);
    strcpy(string, "@");
    strcat(string, staticVar->funcName);
    strcat(string, ".");
    strcat(string, staticVar->varName);
    strcat(string, ".");
    itoa(staticVar->depth, tempStr, 10);
    strcat(string, tempStr);
    strcat(string, " = ");
    strcat(string, LLVM_MODIFIER_map[staticVar->varModifier]);

    if (staticVar->varType == LLVM__I32) {
        strcat(string, " ");
        strcat(string, LLVM_TYPE_map[LLVM__I32]);
        strcat(string, " ");
        itoa(staticVar->values[0], tempStr, 10);
        strcat(string, tempStr);
    } else if (staticVar->varType == LLVM__I32_PTR) {
        strcat(string, " [");
        itoa(staticVar->valuesSize, tempStr, 10);
        strcat(string, tempStr);
        strcat(string, " x ");
        strcat(string, LLVM_TYPE_map[LLVM__I32]);
        strcat(string, "] [");
        for (int i = 0; i < staticVar->valuesSize; i++) {
            strcat(string, LLVM_TYPE_map[LLVM__I32]);
            strcat(string, " ");
            itoa(staticVar->values[i], tempStr, 10);
            strcat(string, tempStr);
            if (i != staticVar->valuesSize - 1) strcat(string, ", ");
        }
        strcat(string, "]");
    } else {
        printf("wrong globalVar LLVM_TYPE! globalVarIdx:%d\n", staticVarIdx);
    }
    free(tempStr);
    return string;
}


#define MAXFUNCTIONSTRINGSIZE 256   //之后要改

char* functionToString(int functionIdx) {
    Function* function = module->functions[functionIdx];
    char* string = malloc(MAXFUNCTIONSTRINGSIZE * sizeof(char));
    memset(string, 0, MAXFUNCTIONSTRINGSIZE);
    char* tempStr = malloc(MAXTEMPSTRSIZE * sizeof(char));
    memset(tempStr, 0, MAXTEMPSTRSIZE);
    strcpy(string, "define ");
    strcat(string, LLVM_MODIFIER_map[function->functionModifier]);
    strcat(string, " ");
    strcat(string, LLVM_TYPE_map[function->returnType]);
    strcat(string, " @");
    strcat(string, function->functionName);
    strcat(string, "(");
    for (int i = 0; i < function->functionAramsSize; i++) {
        strcat(string, LLVM_TYPE_map[function->functionArams[i]]);
        strcat(string, " %");
        itoa(function->functionAramIdx++, tempStr, 10);
        strcat(string, tempStr);
        if (i != function->functionAramsSize - 1) strcat(string, ", ");
    }
    strcat(string, ")");
    strcat(string, " #0");
    free(tempStr);
    return string;
}

