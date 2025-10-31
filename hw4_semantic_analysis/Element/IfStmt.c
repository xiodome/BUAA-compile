#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//IfStmt → 'if' '(' Cond ')' Stmt [ 'else' Stmt ] // j
void dealIfStmt(Node* IfStmt) {
    dealToken(IfStmt, IFTK, "if");

    dealToken(IfStmt, LPARENT, "(");

    Node* Cond = initialNode(CondNd, "<Cond>", IfStmt, "");
    dealCond(Cond);

    //error j
    if (tokens[idx].tkCodeVal != RPARENT) {
        IfStmt->ndError = true;
        isError = true;
        setErrors(tokens[idx - 1].tkLine, 'j');
    } else {
        dealToken(IfStmt, RPARENT, ")");
    }

    Node* Stmt = initialNode(StmtNd, "<Stmt>", IfStmt, "");
    dealStmt(Stmt);

    if (tokens[idx].tkCodeVal == ELSETK) {
        dealToken(IfStmt, ELSETK, "else");

        Node* Stmt = initialNode(StmtNd, "<Stmt>", IfStmt, "");
        dealStmt(Stmt);
    }
}

int processIfStmt(Node* IfStmt) {
    int i = 0;
    processToken(IfStmt->children[i++], "IFTK");
    processToken(IfStmt->children[i++], "LPARENT");
    processCond(IfStmt->children[i++]);
    if (IfStmt->ndError == false) processToken(IfStmt->children[i++], "RPARENT");
    processStmt(IfStmt->children[i++]);
    if (i != IfStmt->childCount && strcmp(IfStmt->children[i]->content, "else") == 0) {
        processToken(IfStmt->children[i++], "ELSETK");
        processStmt(IfStmt->children[i++]);
    }

    return 0;
}