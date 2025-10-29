#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//VarDef → Ident [ '[' ConstExp ']' ] | Ident [ '[' ConstExp ']' ] '=' InitVal
void dealVarDef(Node* VarDef) {
    dealToken(VarDef, IDENFR, tokens[idx].tkName);

    if (tokens[idx].tkCodeVal == LBRACK) {
        dealToken(VarDef, LBRACK, "[");

        Node* ConstExp = initialNode(ConstExpNd, "<ConstExp>", VarDef, "");
        dealConstExp(ConstExp);

        //error k
        if (tokens[idx].tkCodeVal != RBRACK) {
            VarDef->ndError = true;
            isError = true;
            setErrors(tokens[idx - 1].tkLine, 'k');
        } else {
            dealToken(VarDef, RBRACK, "]");
        }
    }    

    if (tokens[idx].tkCodeVal == ASSIGN) {
        dealToken(VarDef, ASSIGN, "=");

        Node* InitVal = initialNode(InitValNd, "<InitVal>", VarDef, "");
        dealInitVal(InitVal);
    }
}
