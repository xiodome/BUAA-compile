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

int processLVal(Node* LVal) { // 返回调用的类型
    int i = 0;
    int varTypeVal;
    char varName[128];

    strcpy(varName, LVal->children[i]->content);
    varTypeVal = canVarUsed(varName);
    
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
        processExp(LVal->children[i++]);
        if (LVal->ndError == false) processToken(LVal->children[i++], "RBRACK");
    }

    return varTypeVal;
}