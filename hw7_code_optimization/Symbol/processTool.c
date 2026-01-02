#include<stdlib.h>
#include<string.h>
#include<stdio.h>
#include<stdbool.h>

#include"../global.h"

int globalVarsCapacity = 32;
int functionDefsCapacity = 8;

void initialSymbolTable() {
    idx=0;tokenCount=0;
    symbolTable = malloc (sizeof(SymbolTable));
    symbolTable->globalVars = malloc(32 * sizeof(Notation*));
    symbolTable->globalVarSize = 0;
    symbolTable->functionDefs = malloc(8 * sizeof(Notation*));
    symbolTable->funcSymMap = malloc(8 * sizeof(FuncSymMap*));
    symbolTable->functionDefSize = 0;
}

FuncSymMap* newFuncSymMap(char* FuncName) {
    FuncSymMap* funcSymMap = malloc(sizeof(FuncSymMap));
    strcpy(funcSymMap->funcName, FuncName);
    funcSymMap->ntMap = malloc(8 * sizeof(Notation**));
    for (int i = 0; i < 8; i++) funcSymMap->ntMap[i] = calloc(8, sizeof(Notation*));
    funcSymMap->mapSize = 1;
    funcSymMap->mapColSize = calloc(8, sizeof(int));
    funcSymMap->nowDepth = 0;

    funcSymMap->mapCapacity = 8;
    funcSymMap->mapColCapacity = malloc(8 * sizeof(int));
    for (int i = 0; i < 8; i++) funcSymMap->mapColCapacity[i] = 8;
    return funcSymMap;
}

Notation* newNotation(int TypeVal, char* Type, char* Name, int Size) {
    Notation* notation = malloc(sizeof(Notation));
    notation->typeVal = TypeVal;
    strcpy(notation->type, Type);
    strcpy(notation->name, Name);
    notation->funcFParamsCount = 0;
    notation->valueSize = Size;
    notation->value = malloc(Size * sizeof(int));
    for (int i = 0 ; i < Size; i++) notation->value[i] = 0;
    notation->isAllZero = 0;    // 默认不是全零，在填值时再确定
    return notation;
}

void undateMapSize() {
    FuncSymMap* funcSymMap = symbolTable->funcSymMap[symbolTable->functionDefSize - 1];
    if (funcSymMap->mapSize >= funcSymMap->mapCapacity) {
        funcSymMap->mapCapacity *= 2;
        funcSymMap->ntMap = realloc(funcSymMap->ntMap, funcSymMap->mapCapacity * sizeof(Notation**));
        funcSymMap->mapColSize = realloc(funcSymMap->mapColSize, funcSymMap->mapCapacity * sizeof(int));
        funcSymMap->mapColCapacity = realloc(funcSymMap->mapColCapacity, funcSymMap->mapCapacity * sizeof(int));
        if (funcSymMap->ntMap == NULL) printf("ntMap Memory allocation failed!\n");
        if (funcSymMap->mapColSize == NULL) printf("mapColSize Memory allocation failed!\n");
        if (funcSymMap->mapColCapacity == NULL) printf("mapColCapacity Memory allocation failed!\n");
        for (int i = funcSymMap->mapSize; i < funcSymMap->mapCapacity; i++) {
            funcSymMap->ntMap[i] = calloc(8, sizeof(Notation*));
            funcSymMap->mapColSize[i] = 0;
            funcSymMap->mapColCapacity[i] = 8;
        }
    }
}

void setGlobalVar(int TypeVal, char* Type, char* Name, int Size) {
    if (symbolTable->globalVarSize >= globalVarsCapacity) {
        globalVarsCapacity *= 2;
        symbolTable->globalVars = realloc(symbolTable->globalVars, globalVarsCapacity * sizeof(Notation*));
        if (symbolTable->globalVars == NULL) printf("globalVars Memory allocation failed!\n");
    }
    Notation* globalVar = newNotation(TypeVal, Type, Name, Size);
    symbolTable->globalVars[symbolTable->globalVarSize++] = globalVar;
}

void setFunctionDef(int TypeVal, char* Type, char* Name) {
    if (symbolTable->functionDefSize >= functionDefsCapacity) {
        functionDefsCapacity *= 2;
        symbolTable->functionDefs = realloc(symbolTable->functionDefs, functionDefsCapacity * sizeof(Notation*));
        symbolTable->funcSymMap = realloc(symbolTable->funcSymMap, functionDefsCapacity * sizeof (FuncSymMap*));
        if (symbolTable->functionDefs == NULL) printf("functionDefs Memory allocation failed!\n");
        if (symbolTable->funcSymMap == NULL) printf("funcSymMap Memory allocation failed!\n");
    }
    Notation* functionDef = newNotation(TypeVal, Type, Name, 0); // 函数不需要
    symbolTable->functionDefs[symbolTable->functionDefSize] = functionDef;
    FuncSymMap* funcSymMap = newFuncSymMap(Name);
    symbolTable->funcSymMap[symbolTable->functionDefSize++] = funcSymMap;
}

// 局部变量声明必定为最新的函数
void setLocalVar(int TypeVal, char* Type, char* Name, int Size) {
    FuncSymMap* funcSymMap = symbolTable->funcSymMap[symbolTable->functionDefSize - 1];
    int nowDepth = funcSymMap->nowDepth;
    if (funcSymMap->mapColSize[nowDepth] >= funcSymMap->mapColCapacity[nowDepth]) {
        funcSymMap->mapColCapacity[nowDepth] *= 2;
        funcSymMap->ntMap[nowDepth] = realloc(funcSymMap->ntMap[nowDepth], funcSymMap->mapColCapacity[nowDepth] * sizeof(Notation*));
        if (funcSymMap->ntMap[nowDepth] == NULL) printf("ntMap[%d] Memory allocation failed!\n", nowDepth);
    }
    Notation* LocalVar = newNotation(TypeVal, Type, Name, Size);
    funcSymMap->ntMap[nowDepth][funcSymMap->mapColSize[nowDepth]++] = LocalVar;
}

bool canVarDefined(char* VarName) { // 变量是否能定义
    if (symbolTable->functionDefSize == 0) { //全局变量
        for (int i = symbolTable->globalVarSize - 1; i >= 0; i--) {
            if (strcmp(VarName, symbolTable->globalVars[i]->name) == 0) return false;
        }
        return true;
    } else {
        FuncSymMap* funcSymMap = symbolTable->funcSymMap[symbolTable->functionDefSize - 1];
        for (int i = funcSymMap->mapColSize[funcSymMap->nowDepth] - 1; i >= 0; i--) {
            if (strcmp(VarName, funcSymMap->ntMap[funcSymMap->nowDepth][i]->name) == 0) return false;
        }
        return true;
    }    
}

int canVarUsed(char* VarName, int* where) { // 变量是否能使用，有则返回符号类型，没有则返回 EMPTY
    if (symbolTable->functionDefSize != 0) {
        FuncSymMap* funcSymMap = symbolTable->funcSymMap[symbolTable->functionDefSize - 1];
        for (int i = funcSymMap->nowDepth; i >= 0; i--) {
            for (int j = funcSymMap->mapColSize[i] - 1; j >= 0; j--) {
                if (strcmp(VarName, funcSymMap->ntMap[i][j]->name) == 0) {
                    where[0] = i;
                    where[1] = j;
                    return funcSymMap->ntMap[i][j]->typeVal;
                }
            }
        }
    }  
    for (int i = symbolTable->globalVarSize - 1; i >= 0; i--) {
        if (strcmp(VarName, symbolTable->globalVars[i]->name) == 0) {
            where[0] = i;
            where[1] = -1;
            return symbolTable->globalVars[i]->typeVal;
        }
    }
    return EMPTY;
}

int hasFunc(char *FuncName) { // 函数是否已定义，有则返回下标，没有则返回-1
        for (int i = symbolTable->functionDefSize - 1; i >= 0; i--) {
            if (strcmp(FuncName, symbolTable->functionDefs[i]->name) == 0) return i;
        } 
    for (int i = symbolTable->globalVarSize - 1; i >= 0; i--) { // 函数不能和全局变量同名
        if (strcmp(FuncName, symbolTable->globalVars[i]->name) == 0) return HASGLOBALVAR;
    }
    // getint 不用定义
    if (strcmp(FuncName, "getint") == 0) return GETINTFUNC;
    return DONTHASFUNC;
}

int getFormatSignCount(char* str) {
    int FormatSignCount = 0;
    int len = strlen(str);
    for (int i = 0; i < len - 1; i++) {
        if (str[i] == '%' && str[i + 1] == 'd') {
            FormatSignCount++;
            i++;
        }
    }
    return FormatSignCount;
}