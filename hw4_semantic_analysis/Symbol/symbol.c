#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include"../global.h"

/*--------------GLOBAL--------------*/
FILE* SYMBOL = NULL;
int serial = 0;
int level = 0;
SymbolTable* symbolTable = NULL;

void Symbol() {
    intiialSerial0();
    process();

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
    
    for (int i = 0; i < serial; i++) {
        for (int j = 0; j < symbolTable[i].notationsCount; j++) {
            fprintf(SYMBOL, "%d %s %s\n", i + 1, symbolTable[i].notations[j]->name, symbolTable[i].notations[j]->typeName);
        }       
    }

    fclose(SYMBOL);
}

void initialSerial0() {
    symbolTable = malloc(sizeof(SymbolTable));
    symbolTable[0].nowLevel = level;
    symbolTable[0].lastSameLevel = NOLASTSAMELEVEL;
    symbolTable[0].nextSameLevel = UNKNOWN;
    symbolTable[0].notations = NULL;
    symbolTable[0].notationsCount = 0;
    symbolTable[0].notationsCapacity = 8;
}