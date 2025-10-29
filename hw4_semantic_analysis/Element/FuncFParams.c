#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//FuncFParams → FuncFParam { ',' FuncFParam }
void dealFuncFParams(Node* FuncFParams) {
    Node* FuncFParam = initialNode(FuncFParamNd, "<FuncFParam>", FuncFParams, "");
    dealFuncFParam(FuncFParam);

    while (tokens[idx].tkCodeVal == COMMA) { //loop till no ,
        dealToken(FuncFParams, COMMA, ",");

        Node* FuncFParam = initialNode(FuncFParamNd, "<FuncFParam>", FuncFParams, "");
        dealFuncFParam(FuncFParam);
    }
}
