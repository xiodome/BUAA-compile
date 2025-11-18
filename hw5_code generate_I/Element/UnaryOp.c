#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//UnaryOp → '+' | '−' | '!'
void dealUnaryOp(Node* UnaryOp) {
    dealToken(UnaryOp, tokens[idx].tkCodeVal, tokens[idx].tkName);
}

int processUnaryOp(Node* UnaryOp) {
    int Op;
    if (strcmp(UnaryOp->children[0]->content, "+") == 0) {
        processToken(UnaryOp->children[0], "PLUS");
        Op = PLUS;
    } else if (strcmp(UnaryOp->children[0]->content, "-") == 0) {
        processToken(UnaryOp->children[0], "MINU");
        Op = MINU;
    } else {
        processToken(UnaryOp->children[0], "NOT");
        Op = NOT;
    }
    return Op;
}