#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//BreakStmt → 'break' ';' // i, m
void dealBreakStmt(Node* BreakStmt) {
    dealToken(BreakStmt, BREAKTK, "break");

    //error i
    if (tokens[idx].tkCodeVal != SEMICN) {
        BreakStmt->ndError = true;
        isError = true;
        setErrors(tokens[idx - 1].tkLine, 'i');
        return;
    }
    dealToken(BreakStmt, SEMICN, ";");
}

int processBreakStmt(Node* BreakStmt) {
    int i = 0;
    processToken(BreakStmt->children[i++], "BREAKTK");

    // error m
    if (loopDepth == 0) {
        int errorLine = tokens[BreakStmt->ndTkIdx].tkLine;
        setErrors(errorLine, 'm');
    }

    if (BreakStmt->ndError == false) processToken(BreakStmt->children[i++], "SEMICN");

    return 0;
}

int LLVMBreakStmt(Node* BreakStmt) {
    addFuncInside(NULL, NOCOND_JR, NO_LABEL, "BREAK_JR_NOCOND", LLVM__BREAK_JR_NOCOND);
    return 0;
}