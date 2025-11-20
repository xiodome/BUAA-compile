#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//ConstDef → Ident [ '[' ConstExp ']' ] '=' ConstInitVal  // b, k
void dealConstDef(Node* ConstDef) {
    dealToken(ConstDef, IDENFR, tokens[idx].tkName);

    if (tokens[idx].tkCodeVal == LBRACK) {
        dealToken(ConstDef, LBRACK, "[");

        Node* ConstExp = initialNode(ConstExpNd, "<ConstExp>", ConstDef, "");
        dealConstExp(ConstExp);

        //error k
        if (tokens[idx].tkCodeVal != RBRACK) {
            ConstDef->ndError = true;
            isError = true;
            setErrors(tokens[idx - 1].tkLine, 'k');
        } else {
            dealToken(ConstDef, RBRACK, "]");
        }       
    }

    dealToken(ConstDef, ASSIGN, "=");

    Node* ConstInitVal = initialNode(ConstInitValNd, "<ConstInitVal>", ConstDef, "");
    dealConstInitVal(ConstInitVal);
}

int processConstDef(Node* ConstDef, int NtTypeVal) {
    int i = 0;
    int ntTypeVal = NtTypeVal;
    char ntType[20] = {'C', 'o', 'n', 's', 't', 'I', 'n', 't', '\0'};
    char ntName[128];
    int size = 1;
    int* Values;

    processToken(ConstDef->children[i], "IDENFR");
    strcpy(ntName, ConstDef->children[i++]->content);
    if (strcmp(ConstDef->children[i]->content, "[") == 0) {
        processToken(ConstDef->children[i++], "LBRACK");
        ntTypeVal = CONSTINTARRAY;
        strcat(ntType, "Array");
        size = processConstExp(ConstDef->children[i++]);
        if (ConstDef->ndError == false) processToken(ConstDef->children[i++], "RBRACK");
    }
    Values = malloc(size * sizeof(int));
    for (int i = 0; i < size; i++) Values[i] = 0;

    // error b
    if (canVarDefined(ntName) == false) {
        int errorLine = tokens[ConstDef->ndTkIdx].tkLine;
        setErrors(errorLine, 'b');
    } else {
        if (symbolTable->functionDefSize == 0) setGlobalVar(ntTypeVal, ntType, ntName, size);
        else {
            int now = symbolTable->funcSymMap[symbolTable->functionDefSize - 1]->nowDepth;
            ConstDef->locate[0] = now;
            ConstDef->locate[1] = symbolTable->funcSymMap[symbolTable->functionDefSize - 1]->mapColSize[now];
            setLocalVar(ntTypeVal, ntType, ntName, size);
        }
    }

    processToken(ConstDef->children[i++], "ASSIGN");
    processConstInitVal(ConstDef->children[i++], Values);

    if (isError == false) {
        Notation* nt;
        FuncSymMap* map;
        if (symbolTable->functionDefSize == 0) nt = symbolTable->globalVars[symbolTable->globalVarSize - 1];
        else {
            map = symbolTable->funcSymMap[symbolTable->functionDefSize - 1];
            nt = map->ntMap[map->nowDepth][map->mapColSize[map->nowDepth] - 1];
        }
        int isAllzero = 1;
        for (int i = 0; i < size; i++) {
            if (Values[i]) isAllzero = 0; 
            nt->value[i] = Values[i];
        }
        nt->isAllZero = isAllzero;
    }

    free(Values);
    return 0;
}

int LLVMConstDef(Node* ConstDef) {
    addFuncInside(ConstDef, NO_JR, NO_LABEL, "ConstDef", LLVM__CONSTDEF);
    return 0;
}