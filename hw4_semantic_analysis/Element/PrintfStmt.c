#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//PrintfStmt → 'printf''('StringConst {','Exp}')'';'
void dealPrintfStmt(Node* PrintfStmt) {
    dealToken(PrintfStmt, PRINTFTK, "printf");

    dealToken(PrintfStmt, LPARENT, "(");

    dealToken(PrintfStmt, STRCON, tokens[idx].tkName);

    while (tokens[idx].tkCodeVal == COMMA) {//loop till no ,
        dealToken(PrintfStmt, COMMA, ",");

        Node* Exp = initialNode(ExpNd, "<Exp>", PrintfStmt, "");
        dealExp(Exp);
    }

    //error j
    if (tokens[idx].tkCodeVal != RPARENT) {
        PrintfStmt->ndError = true;
        isError = true;
        setErrors(tokens[idx - 1].tkLine, 'j');
    } else {
        dealToken(PrintfStmt, RPARENT, ")");
    }

    //error i
    if (tokens[idx].tkCodeVal != SEMICN) {
        PrintfStmt->ndError = true;
        isError = true;
        setErrors(tokens[idx - 1].tkLine, 'i');
        return;
    }
    dealToken(PrintfStmt, SEMICN, ";");
}