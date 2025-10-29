#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//MulExp → UnaryExp | MulExp ('*' | '/' | '%') UnaryExp
//MulExp → UnaryExp { ('*' | '/' | '%') UnaryExp }
void dealMulExp(Node* MulExp) {
    Node* nodes[256] = { NULL };
    int nodeSum = 0;  

    nodes[nodeSum] = initialNode(UnaryExpNd, "<UnaryExp>", NULL, "");
    dealUnaryExp(nodes[nodeSum++]);

    while (isMulOp()) { //loop till no ('*' | '/' | '%')
        nodes[nodeSum++] =  dealToken(NULL, tokens[idx].tkCodeVal, tokens[idx].tkName);

        nodes[nodeSum] = initialNode(UnaryExpNd, "<UnaryExp>", NULL, "");
        dealUnaryExp(nodes[nodeSum++]);
    }

    eliminateTree(MulExp, nodes, nodeSum);
}