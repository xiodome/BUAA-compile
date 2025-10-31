#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//MainFuncDef → 'int' 'main' '(' ')' Block // g, j
void dealMainFuncDef(Node* MainFuncDef) {
    dealToken(MainFuncDef, INTTK, "int");

    dealToken(MainFuncDef, MAINTK, "main");

    dealToken(MainFuncDef, LPARENT, "(");

    //error j
    if (tokens[idx].tkCodeVal != RPARENT) {
        MainFuncDef->ndError = true;
        isError = true;
        setErrors(tokens[idx - 1].tkLine, 'j');
    } else {
        dealToken(MainFuncDef, RPARENT, ")");
    }
    
    Node* Block = initialNode(BlockNd, "<Block>", MainFuncDef, "");
    dealBlock(Block);
}

int processMainFuncDef(Node* MainFuncDef) {
    int i = 0;
    int NtTypeVal = INT;
    char NtType[20] = {'I', 'N', 'T', 'F', 'U', 'N', 'C', '\0'};
    char NtName[128];
    processToken(MainFuncDef->children[i++], "INTTK");
    processToken(MainFuncDef->children[i++], "MAINTK");
    strcpy(NtName, "main");

    setFunctionDef(NtTypeVal, NtType, NtName);

    processToken(MainFuncDef->children[i++], "LPARENT");
    if (MainFuncDef->ndError == false) processToken(MainFuncDef->children[i++], "RPARENT");
    processBlock(MainFuncDef->children[i++], false);

    return 0;
}