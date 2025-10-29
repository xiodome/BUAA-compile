#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//ConstDecl → 'const' BType ConstDef { ',' ConstDef } ';'
void dealConstDecl(Node* ConstDecl) {
    dealToken(ConstDecl, CONSTTK, "const");

    Node* BType = initialNode(BTypeNd, "<BType>", ConstDecl, "");
    dealBType(BType);

    Node* ConstDef = initialNode(ConstDefNd, "<ConstDef>", ConstDecl, "");
    dealConstDef(ConstDef);

    while(tokens[idx].tkCodeVal == COMMA) { // loop till no ,
        dealToken(ConstDecl, COMMA, ",");

        Node* ConstDef = initialNode(ConstDefNd, "<ConstDef>", ConstDecl, "");
        dealConstDef(ConstDef);
    }

    //error i
    if (tokens[idx].tkCodeVal != SEMICN) {
        ConstDecl->ndError = true;
        isError = true;
        setErrors(tokens[idx - 1].tkLine, 'i');
        return;
    }
    dealToken(ConstDecl, SEMICN, ";");
}
