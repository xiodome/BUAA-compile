#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//FuncDef → FuncType Ident '(' [FuncFParams] ')' Block //b, g, j
void dealFuncDef(Node* FuncDef) {
    Node* FuncType = initialNode(FuncTypeNd, "<FuncType>", FuncDef, "");
    dealFuncType(FuncType);

    dealToken(FuncDef, IDENFR, tokens[idx].tkName);

    dealToken(FuncDef, LPARENT, "(");

    if (tokens[idx].tkCodeVal == INTTK) {
        Node* FuncFParams = initialNode(FuncFParamsNd, "<FuncFParams>", FuncDef, "");
        dealFuncFParams(FuncFParams);
    }

    //error j
    if (tokens[idx].tkCodeVal != RPARENT) {
        FuncDef->ndError = true;
        isError = true;
        setErrors(tokens[idx - 1].tkLine, 'j');
    } else {
        dealToken(FuncDef, RPARENT, ")");
    }
    
    Node* Block = initialNode(BlockNd, "<Block>", FuncDef, "");
    dealBlock(Block);
}

int isInVoidFunc = 0;

int processFuncDef(Node* FuncDef) {
    int i = 0;
    int ntTypeVal = EMPTY;
    char ntType[20] = {'I', 'n', 't', 'F', 'u', 'n', 'c', '\0'};
    char ntName[128];

    ntTypeVal = processFuncType(FuncDef->children[i++]);
    if (ntTypeVal == VOIDFUNC) {
        strcpy(ntType, "VoidFunc");
        isInVoidFunc = 1;
    }
    processToken(FuncDef->children[i], "IDENFR");
    strcpy(ntName, FuncDef->children[i++]->content);

    // error b
    if (hasFunc(ntName) != DONTHASFUNC) {
        int errorLine = tokens[FuncDef->ndTkIdx].tkLine;
        setErrors(errorLine, 'b');
    } else {
        setFunctionDef(ntTypeVal, ntType, ntName);
    }

    processToken(FuncDef->children[i++], "LPARENT");
    if (FuncDef->children[i]->type == FuncFParamsNd) {
        Notation* functionDef = symbolTable->functionDefs[symbolTable->functionDefSize - 1];
        functionDef->funcFParamsCount = processFuncFParams(FuncDef->children[i++]);      
    } 
    if (FuncDef->ndError == false) processToken(FuncDef->children[i++], "RPARENT");
    
    processBlock(FuncDef->children[i++], false);
    isInVoidFunc = 0;

    // error g
    if (ntTypeVal == INTFUNC) {
        Node* Block = FuncDef->children[i - 1];
        if (Block->childCount == 2 || Block->children[Block->childCount - 2]->children[0]->children[0]->type != ReturnStmtNd) {
            int tkIdx = Block->children[Block->childCount - 1]->ndTkIdx;
            int errorLine = tokens[tkIdx].tkLine;
            setErrors(errorLine, 'g');
        }
    }
    
    
    return 0;
}
