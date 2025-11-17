#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//ConstInitVal → ConstExp | '{' [ ConstExp { ',' ConstExp } ] '}'
void dealConstInitVal(Node* ConstInitVal) {
    if (tokens[idx].tkCodeVal == LBRACE) {
        dealToken(ConstInitVal, LBRACE, "{");

        if (tokens[idx].tkCodeVal != RBRACE) {
            Node* ConstExp = initialNode(ConstExpNd, "<ConstExp>", ConstInitVal, "");
            dealConstExp(ConstExp);
        }

        while (tokens[idx].tkCodeVal == COMMA) { //loop till no ,
            dealToken(ConstInitVal, COMMA, ",");

            Node* ConstExp = initialNode(ConstExpNd, "<ConstExp>", ConstInitVal, "");
            dealConstExp(ConstExp);
        }
        
        dealToken(ConstInitVal, RBRACE, "}");
    } else if (isConstExp()) {
        Node* ConstExp = initialNode(ConstExpNd, "<ConstExp>", ConstInitVal, "");
        dealConstExp(ConstExp);
    } else {
        printf("unknown ConstInitVal type! idx:%d\n", idx);
    }
}

int processConstInitVal(Node* ConstInitVal, int* Values) {
    int i = 0;
    int ValueIdx = 0;
    if (ConstInitVal->children[0]->type == ConstExpNd) Values[0] = processConstExp(ConstInitVal->children[0]);
    else {
        processToken(ConstInitVal->children[i++], "LBRACE");
        if (ConstInitVal->children[i]->type == ConstExpNd) Values[ValueIdx++] = processConstExp(ConstInitVal->children[i++]);
        while (strcmp(ConstInitVal->children[i]->content, ",") == 0) {
            processToken(ConstInitVal->children[i++], "COMMA");
            Values[ValueIdx++] = processConstExp(ConstInitVal->children[i++]);
        }
        processToken(ConstInitVal->children[i++], "RBRACE");
    }

    return 0;
}