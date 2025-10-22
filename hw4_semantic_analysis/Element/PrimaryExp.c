#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//PrimaryExp → '(' Exp ')' | LVal | Number
void dealPrimaryExp(Node* PrimaryExp) {
    if (tokens[idx].tkCode == LPARENT) {
        dealToken(PrimaryExp, LPARENT, "(");

        Node* Exp = initialNode(ExpNd, "<Exp>", PrimaryExp, "");
        dealExp(Exp);

        //error j
        if (tokens[idx].tkCode != RPARENT) {
            isError = true;
            setErrors(tokens[idx - 1].tkLine, 'j');
            return;
        }
        dealToken(PrimaryExp, RPARENT, ")");
    } else if (tokens[idx].tkCode == IDENFR) {
        Node* LVal = initialNode(LValNd, "<LVal>", PrimaryExp, "");
        dealLVal(LVal);
    } else if (tokens[idx].tkCode == INTCON) {
        Node* Number = initialNode(NumberNd, "<Number>", PrimaryExp, "");
        dealNumber(Number);
    } else {
        printf ("unknown PrimaryExp type! idx:%d\n", idx);
    }
}