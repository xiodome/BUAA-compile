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