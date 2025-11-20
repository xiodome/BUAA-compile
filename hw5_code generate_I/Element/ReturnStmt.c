#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//ReturnStmt → 'return' [Exp] ';' // f, i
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

int processReturnStmt(Node* ReturnStmt) {
    int i = 0;
    int Mode[2] = {NORMALEXP, 0};
    processToken(ReturnStmt->children[i++], "RETURNTK");
    if (i != ReturnStmt->childCount && ReturnStmt->children[i]->type == ExpNd) {
        // error f
        if (isInVoidFunc == true) {
            int errorLine = tokens[ReturnStmt->ndTkIdx].tkLine;
            setErrors(errorLine, 'f');
        }

        processExp(ReturnStmt->children[i++], Mode);
    }
    if (ReturnStmt->ndError == false) processToken(ReturnStmt->children[i++], "SEMICN");

    return 0;
}

int LLVMReturnStmt(Node* ReturnStmt) {
    addFuncInside(ReturnStmt, NO_JR, NO_LABEL, "ReturnStmt", LLVM__RETURNSTMT);
    return 0;
}