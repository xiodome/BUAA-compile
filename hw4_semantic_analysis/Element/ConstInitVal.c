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

int processConstInitVal(Node* ConstInitVal) {
    int i = 0;
    if (ConstInitVal->children[i]->type == ConstExpNd) processConstExp(ConstInitVal->children[i++]);
    else {
        processToken(ConstInitVal->children[i++], "LBRACE");
        if (ConstInitVal->children[i]->type == ConstExpNd) processConstExp(ConstInitVal->children[i++]);
        while (strcmp(ConstInitVal->children[i]->content, ",") == 0) {
            processToken(ConstInitVal->children[i++], "COMMA");
            processConstExp(ConstInitVal->children[i++]);
        }
        processToken(ConstInitVal->children[i++], "RBRACE");
    }

    return 0;
}