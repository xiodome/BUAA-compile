#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//IfStmt → 'if' '(' Cond ')' Stmt [ 'else' Stmt ]
void dealIfStmt(Node* IfStmt) {
    dealToken(IfStmt, IFTK, "if");

    dealToken(IfStmt, LPARENT, "(");

    Node* Cond = initialNode(CondNd, "<Cond>", IfStmt, "");
    dealCond(Cond);

    //error j
    if (tokens[idx].tkCode != RPARENT) {
        isError = true;
        setErrors(tokens[idx - 1].tkLine, 'j');
    } else {
        dealToken(IfStmt, RPARENT, ")");
    }

    Node* Stmt = initialNode(StmtNd, "<Stmt>", IfStmt, "");
    dealStmt(Stmt);

    if (tokens[idx].tkCode == ELSETK) {
        dealToken(IfStmt, ELSETK, "else");

        Node* Stmt = initialNode(StmtNd, "<Stmt>", IfStmt, "");
        dealStmt(Stmt);
    }
}