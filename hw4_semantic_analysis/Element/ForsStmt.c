#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//ForsStmt → 'for' '(' [ForStmt] ';' [Cond] ';' [ForStmt] ')' Stmt
void dealForsStmt(Node* ForsStmt) {
    dealToken(ForsStmt, FORTK, "for");

    dealToken(ForsStmt, LPARENT, "(");

    if (tokens[idx].tkCodeVal == IDENFR) {
        Node* ForStmt = initialNode(ForStmtNd, "<ForStmt>", ForsStmt, "");
        dealForStmt(ForStmt);
    }

    dealToken(ForsStmt, SEMICN, ";");

    if (isCond()) {
        Node* Cond = initialNode(CondNd, "<Cond>", ForsStmt, "");
        dealCond(Cond);
    }

    dealToken(ForsStmt, SEMICN, ";");

    if (tokens[idx].tkCodeVal == IDENFR) {
        Node* ForStmt = initialNode(ForStmtNd, "<ForStmt>", ForsStmt, "");
        dealForStmt(ForStmt);
    }

    dealToken(ForsStmt, RPARENT, ")");

    Node* Stmt = initialNode(StmtNd, "<Stmt>", ForsStmt, "");
    dealStmt(Stmt);
}