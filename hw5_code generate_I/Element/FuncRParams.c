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

int processFuncRParams(Node* FuncRParams, int* FuncRParamsTypeVal) {
    int i = 0;
    int funcRParamsCount = 0;
    int Mode[2] = {NORMALEXP, 0};

    FuncRParamsTypeVal[funcRParamsCount++] = processExp(FuncRParams->children[i++], Mode);
    while (i != FuncRParams->childCount && strcmp(FuncRParams->children[i]->content, ",") == 0) {
        processToken(FuncRParams->children[i++], "COMMA");
        FuncRParamsTypeVal[funcRParamsCount++] = processExp(FuncRParams->children[i++], Mode);
    }

    return funcRParamsCount;
}