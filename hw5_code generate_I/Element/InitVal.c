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

int processInitVal(Node* InitVal) {
    int i = 0;
    if (InitVal->children[0]->type == ExpNd) processExp(InitVal->children[0]);
    else {
        processToken(InitVal->children[i++], "LBRACE");
        if (InitVal->children[i]->type == ExpNd) {
            processExp(InitVal->children[i++]);
            while (strcmp(InitVal->children[i]->content, ",") == 0) {
                processToken(InitVal->children[i++], "COMMA");
                processExp(InitVal->children[i++]);
            }
        }
        processToken(InitVal->children[i++], "RBRACE");
    }

    return 0;
}
