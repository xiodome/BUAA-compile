#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//FuncDef → FuncType Ident '(' [FuncFParams] ')' Block
void dealFuncDef(Node* FuncDef) {
    Node* FuncType = initialNode(FuncTypeNd, "<FuncType>", FuncDef, "");
    dealFuncType(FuncType);

    dealToken(FuncDef, IDENFR, tokens[idx].tkName);

    dealToken(FuncDef, LPARENT, "(");

    if (tokens[idx].tkCodeVal == INTTK) {
        Node* FuncFParams = initialNode(FuncFParamNd, "<FuncFParams>", FuncDef, "");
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
