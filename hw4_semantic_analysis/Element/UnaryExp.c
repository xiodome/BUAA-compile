#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//UnaryExp → PrimaryExp | Ident '(' [FuncRParams] ')' | UnaryOp UnaryExp // c, d, e, j
void dealUnaryExp(Node* UnaryExp) {
    if (isPrimaryExp()) {
        Node* PrimaryExp = initialNode(PrimaryExpNd, "<PrimaryExp>", UnaryExp, "");
        dealPrimaryExp(PrimaryExp);
    } else if (isFuncUsed()) {
        
        dealToken(UnaryExp, IDENFR, tokens[idx].tkName);

        dealToken(UnaryExp, LPARENT, "(");

        if (isFuncRParams()) {
            Node* FuncRParams = initialNode(FuncRParamsNd, "<FuncRParams>", UnaryExp, "");
            dealFuncRParams(FuncRParams);
        }

        //error j
        if (tokens[idx].tkCodeVal != RPARENT) {
            UnaryExp->ndError = true;
            isError = true;
            setErrors(tokens[idx - 1].tkLine, 'j');
            return;
        } 

        dealToken(UnaryExp, RPARENT, ")");
    } else if (isUnaryOp()) {
        Node* UnaryOp = initialNode(UnaryOpNd, "<UnaryOp>", UnaryExp, "");
        dealUnaryOp(UnaryOp);

        Node* TempUnaryExp = initialNode(UnaryExpNd, "<UnaryExp>", UnaryExp, "");
        dealUnaryExp(TempUnaryExp);
    } else {
        printf("unkown UnaryExp type! idx:%d\n", idx);
    }
}

int processUnaryExp(Node* UnaryExp) {
    int i = 0;

    if (UnaryExp->children[0]->type == PrimaryExpNd) processPrimaryExp(UnaryExp->children[0]);
    else if (strcmp(UnaryExp->children[0]->TkCode, "IDENFR") == 0) {
        char funcName[128];
        int funcFParamsCount = -1, funcRParamsCount = 0;
        int* funcRParamsTypeVal = calloc(128, sizeof(int)); //存放实参类型
        strcpy(funcName, UnaryExp->children[i]->content);
        processToken(UnaryExp->children[i++], "IDENFR");

        // error c
        int funcIdx = hasFunc(funcName);
        if (funcIdx != DONTHASFUNC && funcIdx != HASGLOBALVAR) {
            if (funcIdx == PRINTFFUNC || funcIdx == GETINTFUNC) funcFParamsCount = 0;
            else funcFParamsCount = symbolTable->functionDefs[funcIdx]->funcFParamsCount;
        } else {
            int errorLine = tokens[UnaryExp->ndTkIdx].tkLine;
            setErrors(errorLine, 'c');
        }

        processToken(UnaryExp->children[i++], "LPARENT");
        if (i != UnaryExp->childCount && UnaryExp->children[i]->type == FuncRParamsNd) {
            funcRParamsCount = processFuncRParams(UnaryExp->children[i++], funcRParamsTypeVal);
        }
        processToken(UnaryExp->children[i++], "RPARENT");

        // error d
        if (funcFParamsCount != funcRParamsCount && funcFParamsCount != -1) {
            int errorLine = tokens[UnaryExp->ndTkIdx].tkLine;
            setErrors(errorLine, 'd');
        }

        // error e

        free(funcRParamsTypeVal);
        
    } else {
        processUnaryOp(UnaryExp->children[i++]);
        processUnaryExp(UnaryExp->children[i++]);
    }

    return 0;
}