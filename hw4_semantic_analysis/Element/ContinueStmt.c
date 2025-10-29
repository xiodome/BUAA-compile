#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//ContinueStmt → 'continue' ';' 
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