#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//ReturnStmt → 'return' [Exp] ';'
void dealReturnStmt(Node* ReturnStmt) {
    dealToken(ReturnStmt, RETURNTK, "return");

    if (isExp()) {
        Node* Exp = initialNode(ExpNd, "<Exp>", ReturnStmt, "");
        dealExp(Exp);
    }

    //error i
    if (tokens[idx].tkCodeVal != SEMICN) {
        ReturnStmt->ndError = true;
        isError = true;
        setErrors(tokens[idx - 1].tkLine, 'i');
        return;
    }
    dealToken(ReturnStmt, SEMICN, ";");
}