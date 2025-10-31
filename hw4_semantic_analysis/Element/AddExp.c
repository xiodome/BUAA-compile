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

int processAddExp(Node* AddExp) {
    int i = 0;
    char TkCode[20];

    if (AddExp->children[0]->type == AddExpNd) {
        processAddExp(AddExp->children[i++]);
        if (strcmp(AddExp->children[i]->content, "+") == 0) strcpy(TkCode, "PLUS");
        else strcpy(TkCode, "MINU");
        processToken(AddExp->children[i++], TkCode);
        processMulExp(AddExp->children[i++]);
    } else processMulExp(AddExp->children[0]);

    return 0;
}