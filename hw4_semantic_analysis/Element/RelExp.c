#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//RelExp → AddExp | RelExp ('<' | '>' | '<=' | '>=') AddExp
//RelExp → AddExp { ('<' | '>' | '<=' | '>=') AddExp }
void dealRelExp(Node* RelExp) {
    Node* nodes[256] = { NULL };
    int nodeSum = 0; 

    nodes[nodeSum] = initialNode(AddExpNd, "<AddExp>", NULL, "");
    dealAddExp(nodes[nodeSum++]);

    while (isRelOp()) { //loop till no ('<' | '>' | '<=' | '>=')
        nodes[nodeSum++] =  dealToken(NULL, tokens[idx].tkCodeVal, tokens[idx].tkName);

        nodes[nodeSum] = initialNode(AddExpNd, "<AddExp>", NULL, "");
        dealAddExp(nodes[nodeSum++]);
    }

    eliminateTree(RelExp, nodes, nodeSum);
}