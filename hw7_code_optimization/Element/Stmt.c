#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//Stmt → LValStmt | EmptyStmt | BlockStmt | IfStmt | ForsStmt | BreakStmt | ContinueStmt | ReturnStmt | PrintfStmt
void dealStmt(Node* Stmt) {
    if (isLValStmt()) {
        Node* LValStmt = initialNode(LValStmtNd, "<LValStmt>", Stmt, "");
        dealLValStmt(LValStmt);
    } else if (isEmptyStmt()) { //特殊情况
        Node* EmptyStmt = initialNode(EmptyStmtNd, "<EmptyStmt>", Stmt, "");
        dealEmptyStmt(EmptyStmt);
    } else if (isBlockStmt()) {
        Node* BlockStmt = initialNode(BlockStmtNd, "<BlockStmt>", Stmt, "");
        dealBlockStmt(BlockStmt);
    } else if (isIfStmt()) {
        Node* IfStmt = initialNode(IfStmtNd, "<IfStmt>", Stmt, "");
        dealIfStmt(IfStmt);
    } else if (isForsStmt()) {
        Node* ForsStmt = initialNode(ForsStmtNd, "<ForsStmt>", Stmt, "");
        dealForsStmt(ForsStmt);
    } else if (isBreakStmt()) {
        Node* BreakStmt = initialNode(BreakStmtNd, "<BreakStmt>", Stmt, "");
        dealBreakStmt(BreakStmt);
    } else if (isContinueStmt()) {
        Node* ContinueStmt = initialNode(ContinueStmtNd, "<ContinueStmt>", Stmt, "");
        dealContinueStmt(ContinueStmt);
    } else if (isReturnStmt()) {
        Node* ReturnStmt = initialNode(ReturnStmtNd, "<ReturnStmt>", Stmt, "");
        dealReturnStmt(ReturnStmt);
    } else if (isPrintfStmt()) {
        Node* PrintfStmt = initialNode(PrintfStmtNd, "<PrintfStmt>", Stmt, "");
        dealPrintfStmt(PrintfStmt);
    } else {
        printf("unkown Stmt type! idx:%d\n", idx);
    } 
}

int processStmt(Node* Stmt) {
    if      (Stmt->children[0]->type == LValStmtNd)     processLValStmt(Stmt->children[0]);
    else if (Stmt->children[0]->type == EmptyStmtNd)    processEmptyStmt(Stmt->children[0]);
    else if (Stmt->children[0]->type == BlockStmtNd)    processBlockStmt(Stmt->children[0]);
    else if (Stmt->children[0]->type == IfStmtNd)       processIfStmt(Stmt->children[0]);
    else if (Stmt->children[0]->type == ForsStmtNd)     processForsStmt(Stmt->children[0]);
    else if (Stmt->children[0]->type == BreakStmtNd)    processBreakStmt(Stmt->children[0]);
    else if (Stmt->children[0]->type == ContinueStmtNd) processContinueStmt(Stmt->children[0]);
    else if (Stmt->children[0]->type == ReturnStmtNd)   processReturnStmt(Stmt->children[0]);
    else                                                processPrintfStmt(Stmt->children[0]);

    return 0;
}

int LLVMStmt(Node* Stmt) {
    if      (Stmt->children[0]->type == LValStmtNd)     LLVMLValStmt(Stmt->children[0]);
    else if (Stmt->children[0]->type == EmptyStmtNd)    LLVMEmptyStmt(Stmt->children[0]);
    else if (Stmt->children[0]->type == BlockStmtNd)    LLVMBlockStmt(Stmt->children[0]);
    else if (Stmt->children[0]->type == IfStmtNd)       LLVMIfStmt(Stmt->children[0]);
    else if (Stmt->children[0]->type == ForsStmtNd)     LLVMForsStmt(Stmt->children[0]);
    else if (Stmt->children[0]->type == BreakStmtNd)    LLVMBreakStmt(Stmt->children[0]);
    else if (Stmt->children[0]->type == ContinueStmtNd) LLVMContinueStmt(Stmt->children[0]);
    else if (Stmt->children[0]->type == ReturnStmtNd)   LLVMReturnStmt(Stmt->children[0]);
    else                                                LLVMPrintfStmt(Stmt->children[0]);

    return 0;
}