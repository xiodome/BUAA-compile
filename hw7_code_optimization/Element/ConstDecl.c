#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//ConstDecl → 'const' BType ConstDef { ',' ConstDef } ';'  //i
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

int processConstDecl(Node* ConstDecl) {
    int NtTypeVal = EMPTY;
    int i = 0;
    if (processToken(ConstDecl->children[i++], "CONSTTK") == CONSTTK) NtTypeVal = CONST;
    if (processBType(ConstDecl->children[i++]) == INTTK) NtTypeVal = CONSTINT;
    processConstDef(ConstDecl->children[i++], NtTypeVal);
    while (i != ConstDecl->childCount && strcmp(ConstDecl->children[i]->content, ",") == 0) {
        processToken(ConstDecl->children[i++], "COMMA");
        processConstDef(ConstDecl->children[i++], NtTypeVal);
    }
    if (ConstDecl->ndError == false) processToken(ConstDecl->children[i++], "SEMICN");

    return 0;
}

int LLVMConstDecl(Node* ConstDecl) {
    int i = 0;
    for (; ConstDecl->children[i]->type != ConstDefNd; i++);
    for (; i < ConstDecl->childCount && ConstDecl->children[i]->type == ConstDefNd; i+=2) LLVMConstDef(ConstDecl->children[i]);
    return 0;
}