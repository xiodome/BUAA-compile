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
    int NtTypeVal = INTFUNC;
    char NtType[20] = {'I', 'n', 't', 'F', 'u', 'n', 'c', '\0'};
    char NtName[128];
    processToken(MainFuncDef->children[i++], "INTTK");
    processToken(MainFuncDef->children[i++], "MAINTK");
    strcpy(NtName, "main");

    setFunctionDef(NtTypeVal, NtType, NtName);

    processToken(MainFuncDef->children[i++], "LPARENT");
    if (MainFuncDef->ndError == false) processToken(MainFuncDef->children[i++], "RPARENT");
    processBlock(MainFuncDef->children[i++], false);

    // error g
    Node* Block = MainFuncDef->children[i - 1];
    if (Block->childCount == 2 || Block->children[Block->childCount - 2]->children[0]->children[0]->type != ReturnStmtNd) {
        int tkIdx = Block->children[Block->childCount - 1]->ndTkIdx;
        int errorLine = tokens[tkIdx].tkLine;
        setErrors(errorLine, 'g');
    }

    return 0;
}

int LLVMMainFuncDef(Node* MainFuncDef) {
    LLVMBlock(MainFuncDef->children[MainFuncDef->childCount - 1], NULL);
    return 0;
}