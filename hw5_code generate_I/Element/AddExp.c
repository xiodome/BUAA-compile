#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//AddExp → MulExp | AddExp ('+' | '−') MulExp
//AddExp → MulExp { ('+' | '−') MulExp }
void dealAddExp(Node* AddExp) {
    Node* nodes[256] = { NULL };
    int nodeSum = 0; 

    nodes[nodeSum] = initialNode(MulExpNd, "<MulExp>", NULL, "");
    dealMulExp(nodes[nodeSum++]);

    while (isAddOp()) { //loop till no ('+' | '−')
        nodes[nodeSum++] = dealToken(NULL, tokens[idx].tkCodeVal, tokens[idx].tkName);

        nodes[nodeSum] = initialNode(MulExpNd, "<MulExp>", NULL, "");
        dealMulExp(nodes[nodeSum++]);
    }

    eliminateTree(AddExp, nodes, nodeSum);
}

int processAddExp(Node* AddExp, int* Mode) {
    int i = 0;
    char TkCode[20];
    int addExpType = EMPTY;
    int Op, value;

    if (AddExp->children[0]->type == AddExpNd) {
        addExpType = processAddExp(AddExp->children[i++], Mode);
        if (Mode[0] == CONSTEXP) value = Mode[1];
        if (strcmp(AddExp->children[i]->content, "+") == 0) {
            strcpy(TkCode, "PLUS");
            Op = PLUS;
        } else {
            strcpy(TkCode, "MINU");
            Op = MINU;
        }
        processToken(AddExp->children[i++], TkCode);
        if (processMulExp(AddExp->children[i++], Mode) != addExpType) {
            addExpType = EMPTY;

            if (Mode[0] == CONSTEXP) {
                if (Op == PLUS) Mode[1] = value + Mode[1];
                else Mode[1] = value - Mode[1];
            }

        }
    } else addExpType = processMulExp(AddExp->children[0], Mode);

    return addExpType;
}