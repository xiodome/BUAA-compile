#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//InitVal → Exp | '{' [ Exp { ',' Exp } ] '}'
void dealInitVal(Node* InitVal) {
    if (tokens[idx].tkCodeVal == LBRACE) {
        dealToken(InitVal, LBRACE, "{");

        if (tokens[idx].tkCodeVal != RBRACE) {
            Node* Exp = initialNode(ExpNd, "<Exp>", InitVal, "");
            dealExp(Exp);
        }

        while (tokens[idx].tkCodeVal != RBRACE) { //loop till }
            dealToken(InitVal, COMMA, ",");

            Node* Exp = initialNode(ExpNd, "<Exp>", InitVal, "");
            dealExp(Exp);
        }

        dealToken(InitVal, RBRACE, "}");
    } else if (isExp()) {
        Node* Exp = initialNode(ExpNd, "<Exp>", InitVal, "");
        dealExp(Exp);
    } else {
        printf("unknown InitVal type! idx:%d", idx);
    }
}

int processInitVal(Node* InitVal, int** Values) {
    int i = 0;
    int Mode[2] = {Values[0][0], 0};
    int valueIdx = 0;
    if (InitVal->children[0]->type == ExpNd) {
        processExp(InitVal->children[0], Mode);
        if (Mode[0] == CONSTEXP) Values[1][0] = Mode[1];
    } else {
        processToken(InitVal->children[i++], "LBRACE");
        if (InitVal->children[i]->type == ExpNd) {
            processExp(InitVal->children[i++], Mode);
            if (Mode[0] == CONSTEXP && valueIdx < Values[0][1]) Values[1][valueIdx++] = Mode[1];
            while (strcmp(InitVal->children[i]->content, ",") == 0) {
                processToken(InitVal->children[i++], "COMMA");
                processExp(InitVal->children[i++], Mode);
                if (Mode[0] == CONSTEXP && valueIdx < Values[0][1]) Values[1][valueIdx++] = Mode[1];
            }
        }
        processToken(InitVal->children[i++], "RBRACE");

        if (Mode[0] == CONSTEXP)
            while (valueIdx < Values[0][1]) Values[1][valueIdx++] = 0; // 未装填满的情况
    }

    return 0;
}
