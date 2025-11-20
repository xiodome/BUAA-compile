#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//ContinueStmt → 'continue' ';' // i, m
void dealContinueStmt(Node* ContinueStmt) {
    dealToken(ContinueStmt, CONTINUETK, "continue");

    //error i
    if (tokens[idx].tkCodeVal != SEMICN) {
        ContinueStmt->ndError = true;
        isError = true;
        setErrors(tokens[idx - 1].tkLine, 'i');
        return;
    }
    dealToken(ContinueStmt, SEMICN, ";");
}

int processContinueStmt(Node* ContinueStmt){
    int i = 0;
    processToken(ContinueStmt->children[i++], "CONTINUETK");

    // error m
    if (loopDepth == 0) {
        int errorLine = tokens[ContinueStmt->ndTkIdx].tkLine;
        setErrors(errorLine, 'm');
    }

    if (ContinueStmt->ndError == false) processToken(ContinueStmt->children[i++], "SEMICN");

    return 0;
}

int LLVMContinueStmt(Node* ContinueStmt) {
    addFuncInside(NULL, NOCOND_JR, NO_LABEL, "CONTINUE_JR_NOCOND", LLVM__CONTINUE_JR_NOCOND);
    return 0;
}