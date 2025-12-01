#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//VarDecl → [ 'static' ] BType VarDef { ',' VarDef } ';' //i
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

int processVarDecl(Node* VarDecl) {
    int i = 0;
    int ntTypeVal = EMPTY;

    if (strcmp(VarDecl->children[i]->content, "static") == 0) {
        processToken(VarDecl->children[i++], "STATICTK");
        ntTypeVal = STATIC;
    }
    if (processBType(VarDecl->children[i++]) == INTTK) ntTypeVal = (ntTypeVal != EMPTY) ? STATICINT : INT;
    processVarDef(VarDecl->children[i++], ntTypeVal);
    while (i != VarDecl->childCount && strcmp(VarDecl->children[i]->content, ",") == 0) {
        processToken(VarDecl->children[i++], "COMMA");
        processVarDef(VarDecl->children[i++], ntTypeVal);
    }
    if (VarDecl->ndError == false) processToken(VarDecl->children[i++], "SEMICN");

    return 0;
}

int LLVMVarDecl(Node* VarDecl) {
    int i = 0;
    for (; VarDecl->children[i]->type != VarDefNd; i++);
    for (; i < VarDecl->childCount && VarDecl->children[i]->type == VarDefNd; i+=2) LLVMVarDef(VarDecl->children[i]);
    return 0;
}