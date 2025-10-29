#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//VarDecl → [ 'static' ] BType VarDef { ',' VarDef } ';'
void dealVarDecl(Node* VarDecl) {
    if (tokens[idx].tkCodeVal == STATICTK) {
        dealToken(VarDecl, STATICTK, "static");
    }

    Node* BType = initialNode(BTypeNd, "<BType>", VarDecl, "");
    dealBType(BType);

    Node* VarDef = initialNode(VarDefNd, "<VarDef>", VarDecl, "");
    dealVarDef(VarDef);

    while (tokens[idx].tkCodeVal == COMMA) { //loop till no ,
        dealToken(VarDecl, COMMA, ",");

        Node* VarDef = initialNode(VarDefNd, "<VarDef>", VarDecl, "");
        dealVarDef(VarDef);
    }
    
    //error i
    if (tokens[idx].tkCodeVal != SEMICN) {
        VarDecl->ndError = true;
        isError = true;
        setErrors(tokens[idx - 1].tkLine, 'i');
        return;
    }
    dealToken(VarDecl, SEMICN, ";");
}