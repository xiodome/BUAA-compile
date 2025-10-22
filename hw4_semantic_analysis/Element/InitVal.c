#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//InitVal → Exp | '{' [ Exp { ',' Exp } ] '}'
void dealInitVal(Node* InitVal) {
    if (tokens[idx].tkCode == LBRACE) {
        dealToken(InitVal, LBRACE, "{");

        if (tokens[idx].tkCode != RBRACE) {
            Node* Exp = initialNode(ExpNd, "<Exp>", InitVal, "");
            dealExp(Exp);
        }

        while (tokens[idx].tkCode != RBRACE) { //loop till }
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