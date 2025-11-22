#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//PrimaryExp → '(' Exp ')' | LVal | Number // j
void dealPrimaryExp(Node* PrimaryExp) {
    if (tokens[idx].tkCodeVal == LPARENT) {
        dealToken(PrimaryExp, LPARENT, "(");

        Node* Exp = initialNode(ExpNd, "<Exp>", PrimaryExp, "");
        dealExp(Exp);

        //error j
        if (tokens[idx].tkCodeVal != RPARENT) {
            PrimaryExp->ndError = true;
            isError = true;
            setErrors(tokens[idx - 1].tkLine, 'j');
            return;
        }
        dealToken(PrimaryExp, RPARENT, ")");
    } else if (tokens[idx].tkCodeVal == IDENFR) {
        Node* LVal = initialNode(LValNd, "<LVal>", PrimaryExp, "");
        dealLVal(LVal);
    } else if (tokens[idx].tkCodeVal == INTCON) {
        Node* Number = initialNode(NumberNd, "<Number>", PrimaryExp, "");
        dealNumber(Number);
    } else {
        printf ("unknown PrimaryExp type! idx:%d\n", idx);
    }
}

int processPrimaryExp(Node* PrimaryExp, int* Mode) { //返回类型
    int i = 0;
    int primaryExpType = EMPTY;

    if (strcmp(PrimaryExp->children[0]->content, "(") == 0) {
        processToken(PrimaryExp->children[i++], "LPARENT");
        primaryExpType = processExp(PrimaryExp->children[i++], Mode);
        if (PrimaryExp->ndError == false) processToken(PrimaryExp->children[i++], "RPARENT");
    } else if (PrimaryExp->children[0]->type == LValNd) {    
        primaryExpType = processLVal(PrimaryExp->children[0], Mode);
        if (primaryExpType == INTARRAY || primaryExpType == STATICINTARRAY || primaryExpType == CONSTINTARRAY) primaryExpType = ARRAY;
        else if (primaryExpType == INT || primaryExpType == STATICINT || primaryExpType == CONSTINT) primaryExpType = INT;
    } else {
        primaryExpType = INT;
        processNumber(PrimaryExp->children[0], Mode);
    }

    return primaryExpType;
}

int LLVMPrimaryExp(Node* PrimaryExp, int* Mode) {
    if (strcmp(PrimaryExp->children[0]->content, "(") == 0) LLVMExp(PrimaryExp->children[1], Mode);
    else if (PrimaryExp->children[0]->type == LValNd) LLVMLVal(PrimaryExp->children[0], Mode, 1);
    else LLVMNumber(PrimaryExp->children[0], Mode);

    return 0;
}