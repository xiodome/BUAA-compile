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

int processPrimaryExp(Node* PrimaryExp) {
    int i = 0;

    if (strcmp(PrimaryExp->children[0]->content, "(") == 0) {
        processToken(PrimaryExp->children[i++], "LPARENT");
        processExp(PrimaryExp->children[i++]);
        if (PrimaryExp->ndError == false) processToken(PrimaryExp->children[i++], "RPARENT");
    } else if (PrimaryExp->children[0]->type == LValNd) processLVal(PrimaryExp->children[0]);
    else processNumber(PrimaryExp->children[0]);

    return 0;
}