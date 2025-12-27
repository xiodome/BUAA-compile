#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//LValStmt → LVal '=' Exp ';' // h, i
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

int processLValStmt(Node* LValStmt) {
    int i = 0;
    int varType;
    int Mode[2] = {NORMALEXP, 0};

    varType = processLVal(LValStmt->children[i++], Mode);

    // error h
    if (varType == CONSTINT || varType == CONSTINTARRAY) {
        int errorLine = tokens[LValStmt->ndTkIdx].tkLine;
        setErrors(errorLine, 'h');
    }

    processToken(LValStmt->children[i++], "ASSIGN");
    processExp(LValStmt->children[i++], Mode);
    if (LValStmt->ndError == false) processToken(LValStmt->children[i++], "SEMICN");

    return 0;
}

int LLVMLValStmt(Node* LValStmt) {
    addFuncInside(LValStmt, NO_JR, NO_LABEL, "LValStmt", LLVM__LVALSTMT);
    return 0;
}