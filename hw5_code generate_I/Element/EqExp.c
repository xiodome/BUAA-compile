#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//EqExp → RelExp | EqExp ('==' | '!=') RelExp
//EqExp → RelExp { ('==' | '!=') RelExp }
void dealEqExp(Node* EqExp) {
    Node* nodes[256] = { NULL };
    int nodeSum = 0; 

    nodes[nodeSum] = initialNode(RelExpNd, "<RelExp>", NULL, "");
    dealRelExp(nodes[nodeSum++]);

    while (isEqOp()) { //loop till no ('==' | '!=')
        nodes[nodeSum++] =  dealToken(NULL, tokens[idx].tkCodeVal, tokens[idx].tkName);

        nodes[nodeSum] = initialNode(RelExpNd, "<RelExp>", NULL, "");
        dealRelExp(nodes[nodeSum++]);
    }

    eliminateTree(EqExp, nodes, nodeSum);
}

int processEqExp(Node* EqExp) {
    int i = 0;
    char TkCode[20];

    if (EqExp->children[0]->type == EqExpNd) {
        processEqExp(EqExp->children[i++]);
        if (i >= EqExp->childCount) return 0;
        if (strcmp(EqExp->children[i]->content, "==") == 0) strcpy(TkCode, "EQL");
        else strcpy(TkCode, "NEQ");
        processToken(EqExp->children[i++], TkCode);
        if (i >= EqExp->childCount) return 0;
        processRelExp(EqExp->children[i++]);
    } else processRelExp(EqExp->children[0]);

    return 0;
}