#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//ForsStmt → 'for' '(' [ForStmt] ';' [Cond] ';' [ForStmt] ')' Stmt // h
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

int processForsStmt(Node* ForsStmt) {
    int i = 0;
    processToken(ForsStmt->children[i++], "FORTK");
    if (i >= ForsStmt->childCount) return 0;
    processToken(ForsStmt->children[i++], "LPARENT");
    if (i >= ForsStmt->childCount) return 0;
    if (ForsStmt->children[i]->type == ForStmtNd) processForStmt(ForsStmt->children[i++]);
    if (i >= ForsStmt->childCount) return 0;
    processToken(ForsStmt->children[i++], "SEMICN");
    if (i >= ForsStmt->childCount) return 0;
    if (ForsStmt->children[i]->type == CondNd) processCond(ForsStmt->children[i++]);
    if (i >= ForsStmt->childCount) return 0;
    processToken(ForsStmt->children[i++], "SEMICN");
    if (i >= ForsStmt->childCount) return 0;
    if (ForsStmt->children[i]->type == ForStmtNd) processForStmt(ForsStmt->children[i++]);
    if (i >= ForsStmt->childCount) return 0;
    processToken(ForsStmt->children[i++], "RPARENT");
    if (i >= ForsStmt->childCount) return 0;
    loopDepth++;
    processStmt(ForsStmt->children[i++]);
    loopDepth--;

    return 0;
}