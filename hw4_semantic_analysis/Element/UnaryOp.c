#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//UnaryOp → '+' | '−' | '!'
void dealUnaryOp(Node* UnaryOp) {
    dealToken(UnaryOp, tokens[idx].tkCode, tokens[idx].tkName);
}