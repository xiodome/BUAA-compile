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
        fprintfSymbol();
    } 
}

/*
 *D:\\Workspace\\github\\BUAA-compile\\hw4_semantic_analysis\\Output\\
 */
void fprintfSymbol() {
    SYMBOL = fopen("D:\\Workspace\\github\\BUAA-compile\\hw4_semantic_analysis\\Output\\symbol.txt", "w");
    if (SYMBOL == NULL) {
        printf("can't open symbol.txt!\n");
    }   

    int serial = 1;
    for (int i = 0; i < symbolTable->globalVarSize; i++) {
        fprintf(SYMBOL, "%d %s %s\n", serial, symbolTable->globalVars[i]->name, symbolTable->globalVars[i]->type);
    }
    for (int i = 0; i < symbolTable->functionDefSize - 1; i++) { // main 函数不用
        fprintf(SYMBOL, "%d %s %s\n", serial, symbolTable->functionDefs[i]->name, symbolTable->functionDefs[i]->type);
    }
    serial++;
    for (int i = 0; i < symbolTable->functionDefSize; i++) {
        for (int j = 0; j < symbolTable->funcSymMap[i]->mapSize; j++) {
            for (int k = 0; k < symbolTable->funcSymMap[i]->mapColSize[j]; k++) {
                fprintf(SYMBOL, "%d %s %s\n", serial, symbolTable->funcSymMap[i]->ntMap[j][k]->name, symbolTable->funcSymMap[i]->ntMap[j][k]->type);
            }
            serial++;
        }
    }

    fclose(SYMBOL);
}