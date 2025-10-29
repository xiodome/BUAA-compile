#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//LVal → Ident ['[' Exp ']']
void dealLVal(Node* LVal) {
    dealToken(LVal, IDENFR, tokens[idx].tkName);

    if (tokens[idx].tkCodeVal == LBRACK) {
        dealToken(LVal, LBRACK, "[");

        Node* Exp = initialNode(ExpNd, "<Exp>", LVal, "");
        dealExp(Exp);

        //error k
        if (tokens[idx].tkCodeVal != RBRACK) {
            isError = true;
            setErrors(tokens[idx - 1].tkLine, 'k');
            return;
        }
        dealToken(LVal, RBRACK, "]");
    }
}