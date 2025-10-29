#include<stdlib.h>
#include<string.h>
#include<stdio.h>
#include<stdbool.h>

#include"../global.h"

void initialSerial() {
    serial++;
    symbolTable = realloc(symbolTable, (serial) * sizeof(SymbolTable));
    symbolTable[serial].nowLevel = level;
    symbolTable[serial].lastSameLevel = getLastSameLevel();
    symbolTable[serial].nextSameLevel = UNKNOWN;
    symbolTable[serial].notations = NULL;
    symbolTable[serial].notationsCount = 0;
    symbolTable[serial].notationsCapacity = 8;
}

int getLastSameLevel() {
    for (int i = serial - 1; i >= level; i--) {
        if (symbolTable[i].nowLevel == level) {
            symbolTable[i].nextSameLevel = serial;
            return i;
        }
    }
    return NOLASTSAMELEVEL;
}

void setNotation(int Type, char* TypeName, char* Name) {
    if (symbolTable[serial].notationsCount >= symbolTable[serial].notationsCapacity) {
        symbolTable[serial].notationsCapacity = symbolTable[serial].notationsCapacity * 2;
        symbolTable[serial].notations = realloc(symbolTable[serial].notations, symbolTable[serial].notationsCapacity * sizeof(Notation*));
        if (symbolTable[serial].notations == NULL) {
            fprintf(stderr, "Memory allocation failed!\n");
            exit(EXIT_FAILURE);
        }
    }
    symbolTable[serial].notations[symbolTable[serial].notationsCount]->type = Type;
    strcpy(symbolTable[serial].notations[symbolTable[serial].notationsCount]->typeName, TypeName);
    strcpy(symbolTable[serial].notations[symbolTable[serial].notationsCount]->name, Name);
    symbolTable[serial].notationsCount++;
}

bool hasSameNameNotationSameSerial(char* Name) {
    for (int i = 0; i < symbolTable[serial].notationsCount; i++) {
        if (strcmp(Name, symbolTable[serial].notations[i]) == 0) return true;
    }
    return false;
}

int isNotationDefinded(char* Name) {
    int i = serial;
    while (i != NOLASTSAMELEVEL) {
        for (int j = 0; j < symbolTable[i].notationsCount; j++) {
            if (strcmp(Name, symbolTable[i].notations[j]) == 0) return i;
        }
        i = symbolTable[i].lastSameLevel;
    }
    return 0;
}

void undateLevel(int type) {
    if (type == INBLOCK) {
        level++;
    } else if (type == OUTBLOCK) {
        if (level == 0) printf("no more block, can't OUTBLOCK!\n");
        else level--;
    } else {
        printf("unknow level update type!\n");
    }
}