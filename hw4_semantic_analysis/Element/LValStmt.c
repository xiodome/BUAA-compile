#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//LValStmt → LVal '=' Exp ';'
void dealLValStmt(Node* LValStmt) {
    Node* LVal = initialNode(LValNd, "<LVal>", LValStmt, "");
    dealLVal(LVal);

    dealToken(LValStmt, ASSIGN, "=");

    Node* Exp = initialNode(ExpNd, "<Exp>", LValStmt, "");
    dealExp(Exp);

    //error i
    if (tokens[idx].tkCodeVal != SEMICN) {
        LValStmt->ndError = true;
        isError = true;
        setErrors(tokens[idx - 1].tkLine, 'i');
        return;
    }
    dealToken(LValStmt, SEMICN, ";");
}