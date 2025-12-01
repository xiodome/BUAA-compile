#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//EmptyStmt → [Exp] ';' // i, l
void dealEmptyStmt(Node* EmptyStmt) {
    if (isExp()) {
        Node* Exp = initialNode(ExpNd, "<Exp>", EmptyStmt, "");
        dealExp(Exp);
    }
    
    //error i
    if (tokens[idx].tkCodeVal != SEMICN) {
        EmptyStmt->ndError = true;
        isError = true;
        setErrors(tokens[idx - 1].tkLine, 'i');
        return;
    }
    dealToken(EmptyStmt, SEMICN, ";");
}

int processEmptyStmt(Node* EmptyStmt) {
    int i = 0;
    int Mode[2] = {NORMALEXP, 0};
    if (EmptyStmt->childCount == 0) return 0;
    if (EmptyStmt->children[i]->type == ExpNd) processExp(EmptyStmt->children[i++], Mode);
    if (i >= EmptyStmt->childCount) return 0;
    if (EmptyStmt->ndError == false) processToken(EmptyStmt->children[i++], "SEMICN");

    return 0;
}

int LLVMEmptyStmt(Node* EmptyStmt) {
    addFuncInside(EmptyStmt, NO_JR, NO_LABEL, "EmptyStmt", LLVM__EMPTYSTMT);
    return 0;
}