#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//FuncRParams → Exp { ',' Exp }
void dealFuncRParams(Node* FuncRParams) {
    Node* Exp = initialNode(ExpNd, "<Exp>", FuncRParams, "");
    dealExp(Exp);

    while (tokens[idx].tkCodeVal == COMMA) {//loop till no ,
        dealToken(FuncRParams, COMMA, ",");

        Node* Exp = initialNode(ExpNd, "<Exp>", FuncRParams, "");
        dealExp(Exp);
    }
}

int processFuncRParams(Node* FuncRParams) {
    int i = 0;
    int funcRParamsCount = 0;

    processExp(FuncRParams->children[i++]);
    funcRParamsCount++;
    while (i != FuncRParams->childCount && strcmp(FuncRParams->children[i]->content, ",") == 0) {
        processToken(FuncRParams->children[i++], "COMMA");
        processExp(FuncRParams->children[i++]);
        funcRParamsCount++;
    }

    return funcRParamsCount;
}