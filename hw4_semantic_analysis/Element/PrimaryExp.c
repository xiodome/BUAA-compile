#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//PrimaryExp → '(' Exp ')' | LVal | Number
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