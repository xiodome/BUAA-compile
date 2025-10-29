#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//UnaryExp → PrimaryExp | Ident '(' [FuncRParams] ')' | UnaryOp UnaryExp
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