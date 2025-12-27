#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include"../global.h"

/*--------------GLOBAL--------------*/
FILE* SYMBOL = NULL;
SymbolTable* symbolTable = NULL;
bool isInVoidFunc = false;
int loopDepth = 0;

void Symbol() {
    initialSymbolTable();
    processCompUnit(CompUnit);

    if (isError == true) {
        fprintfErrors();
        //fprintfSymbol();
    } else {
        //fprintfSymbol();
    } 
}

/*
 *D:\\Workspace\\github\\BUAA-compile\\hw7_code_optimization\\Output\\
 */
void fprintfSymbol() {
    SYMBOL = fopen("D:\\Workspace\\github\\BUAA-compile\\hw7_code_optimization\\Output\\symbol.txt", "w");
    if (SYMBOL == NULL) {
        printf("can't open symbol.txt!\n");
    }   

    int serial = 1;
    for (int i = 0; i < symbolTable->globalVarSize; i++) {
        fprintf(SYMBOL, "%d %s %s\n", serial, symbolTable->globalVars[i]->name, symbolTable->globalVars[i]->type);
        fprintfValues(symbolTable->globalVars[i]);
    }
    for (int i = 0; i < symbolTable->functionDefSize - 1; i++) { // main 函数不用
        fprintf(SYMBOL, "%d %s %s\n", serial, symbolTable->functionDefs[i]->name, symbolTable->functionDefs[i]->type);
    }
    serial++;
    for (int i = 0; i < symbolTable->functionDefSize; i++) {
        for (int j = 0; j < symbolTable->funcSymMap[i]->mapSize; j++) {
            for (int k = 0; k < symbolTable->funcSymMap[i]->mapColSize[j]; k++) {
                fprintf(SYMBOL, "%d %s %s\n", serial, symbolTable->funcSymMap[i]->ntMap[j][k]->name, symbolTable->funcSymMap[i]->ntMap[j][k]->type);
                fprintfValues(symbolTable->funcSymMap[i]->ntMap[j][k]);
            }
            serial++;
        }
    }

    fclose(SYMBOL);
}

void fprintfValues(Notation* nt) {
    if (nt->typeVal == INTARRAY || nt->typeVal == CONSTINTARRAY || nt->typeVal == STATICINTARRAY) {
        fprintf(SYMBOL, "values: {");
        for (int temp = 0; temp < nt->valueSize; temp++){
            fprintf(SYMBOL, "%d", nt->value[temp]);
            if (temp != nt->valueSize - 1)
                fprintf(SYMBOL, ", ");
        }       
        fprintf(SYMBOL, "}"); 
    } else fprintf(SYMBOL, "values: %d", nt->value[0]);
    fprintf(SYMBOL, "\n\n");
}

void freeSymbol() {
    if (symbolTable == NULL) return;

    // 释放全局变量
    if (symbolTable->globalVars) {
        for (int i = 0; i < symbolTable->globalVarSize; i++) freeNotation(symbolTable->globalVars[i]);
        free(symbolTable->globalVars);
    }
    
    // 释放函数定义
    if (symbolTable->functionDefs) {
        for (int i = 0; i < symbolTable->functionDefSize; i++) freeNotation(symbolTable->functionDefs[i]);
        free(symbolTable->functionDefs);
    }

    // 释放函数符号表
    if (symbolTable->funcSymMap) {
        for (int i = 0; i < symbolTable->functionDefSize; i++) freeFuncSymMap(symbolTable->funcSymMap[i]);
        free(symbolTable->funcSymMap);
    }

    symbolTable = NULL;
}

void freeNotation(Notation* notation) {
    if (notation == NULL) return;

    if (notation->value) {
        free(notation->value);
    }

    free(notation);
}

void freeFuncSymMap(FuncSymMap* funcSymMap) {
    if (funcSymMap == NULL) return;

    for (int i = 0; i < funcSymMap->mapSize; i++) {
        for (int j = 0; j < funcSymMap->mapColSize[i]; j++) {
            freeNotation(funcSymMap->ntMap[i][j]);
        }
        free(funcSymMap->ntMap[i]);
    }
    free(funcSymMap->ntMap);

    free(funcSymMap->mapColSize);
    free(funcSymMap->mapColCapacity);

    free(funcSymMap);
}