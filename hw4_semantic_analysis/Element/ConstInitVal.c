#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//ConstInitVal → ConstExp | '{' [ ConstExp { ',' ConstExp } ] '}'
void dealConstInitVal(Node* ConstInitVal) {
    if (tokens[idx].tkCode == LBRACE) {
        dealToken(ConstInitVal, LBRACE, "{");

        if (tokens[idx].tkCode != RBRACE) {
            Node* ConstExp = initialNode(ConstExpNd, "<ConstExp>", ConstInitVal, "");
            dealConstExp(ConstExp);
        }

        while (tokens[idx].tkCode == COMMA) { //loop till no ,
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