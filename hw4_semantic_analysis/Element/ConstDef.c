#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//ConstDef → Ident [ '[' ConstExp ']' ] '=' ConstInitVal
void dealConstDef(Node* ConstDef) {
    dealToken(ConstDef, IDENFR, tokens[idx].tkName);

    if (tokens[idx].tkCodeVal == LBRACK) {
        dealToken(ConstDef, LBRACK, "[");

        Node* ConstExp = initialNode(ConstExpNd, "<ConstExp>", ConstDef, "");
        dealConstExp(ConstExp);

        //error k
        if (tokens[idx].tkCodeVal != RBRACK) {
            ConstDef->ndError = true;
            isError = true;
            setErrors(tokens[idx - 1].tkLine, 'k');
        } else {
            dealToken(ConstDef, RBRACK, "]");
        }       
    }

    dealToken(ConstDef, ASSIGN, "=");

    Node* ConstInitVal = initialNode(ConstInitValNd, "<ConstInitVal>", ConstDef, "");
    dealConstInitVal(ConstInitVal);
}