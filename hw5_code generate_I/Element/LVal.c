#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//LVal → Ident ['[' Exp ']'] // c, k
void dealLVal(Node* LVal) {
    dealToken(LVal, IDENFR, tokens[idx].tkName);

    if (tokens[idx].tkCodeVal == LBRACK) {
        dealToken(LVal, LBRACK, "[");

        Node* Exp = initialNode(ExpNd, "<Exp>", LVal, "");
        dealExp(Exp);

        //error k
        if (tokens[idx].tkCodeVal != RBRACK) {
            LVal->ndError = true;
            isError = true;
            setErrors(tokens[idx - 1].tkLine, 'k');
            return;
        }
        dealToken(LVal, RBRACK, "]");
    }
}

int processLVal(Node* LVal, int* Mode) { // 返回调用的类型
    int i = 0;
    int varTypeVal;
    char varName[128];

    int arrayIdx[2] = {CONSTEXP, 0}; //用于计算数组下标
    int where[2];

    strcpy(varName, LVal->children[i]->content);
    varTypeVal = canVarUsed(varName, where);
    
    // error c
    if (varTypeVal == EMPTY) {
        int errorLine = tokens[LVal->ndTkIdx].tkLine;
        setErrors(errorLine, 'c');
    }

    processToken(LVal->children[i++], "IDENFR");
    if (i != LVal->childCount && strcmp(LVal->children[i]->content, "[") == 0) {
        // 调用数组元素
        if (varTypeVal == INTARRAY) varTypeVal = INT;
        if (varTypeVal == STATICINTARRAY) varTypeVal = STATICINT;
        if (varTypeVal == CONSTINTARRAY) varTypeVal = CONSTINT;

        processToken(LVal->children[i++], "LBRACK");
        processExp(LVal->children[i++], arrayIdx);
        if (LVal->ndError == false) processToken(LVal->children[i++], "RBRACK");
    }


    if (Mode[0] == CONSTEXP) { // 需要求值
        Notation* nt;
        if (symbolTable->functionDefSize == 0) nt = symbolTable->globalVars[where[0]];  // 还在全局变量
        else nt = symbolTable->funcSymMap[symbolTable->functionDefSize - 1]->ntMap[where[0]][where[1]];
        if (arrayIdx[1] < nt->valueSize) Mode[1] = nt->value[arrayIdx[1]]; // 若不是数组元素，则就是第一个
        else printf("index out of range, From LVar!\n");
    }

    return varTypeVal;
}