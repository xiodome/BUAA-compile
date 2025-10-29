#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//MainFuncDef → 'int' 'main' '(' ')' Block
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
