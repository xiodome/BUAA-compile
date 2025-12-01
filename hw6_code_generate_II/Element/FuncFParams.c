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

int processFuncFParams(Node* FuncFParams) {
    int i = 0;
    int funcFParamsCount = 0;
    processFuncFParam(FuncFParams->children[i++]);
    funcFParamsCount++;
    while (i != FuncFParams->childCount && strcmp(FuncFParams->children[i]->content, ",") == 0) {
        processToken(FuncFParams->children[i++], "COMMA");
        processFuncFParam(FuncFParams->children[i++]);
        funcFParamsCount++;
    }

    return funcFParamsCount;
}

int LLVMFuncFParams(Node* FuncFParams, FuncInside** FParamsInside) {     
    for (int i = 0; i < FuncFParams->childCount; i+=2) {
        LLVMFuncFParam(FuncFParams->children[i], FParamsInside[i / 2], i / 2);
    }
    return 0;
}