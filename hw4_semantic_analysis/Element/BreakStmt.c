#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//BreakStmt → 'break' ';' 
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