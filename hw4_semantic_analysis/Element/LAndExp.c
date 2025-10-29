#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//LAndExp → EqExp | LAndExp '&&' EqExp
//LAndExp → EqExp { '&&' EqExp }
void dealLAndExp(Node* LAndExp) {
    Node* nodes[256] = { NULL };
    int nodeSum = 0; 

    nodes[nodeSum] = initialNode(EqExpNd, "<EqExp>", NULL, "");
    dealEqExp(nodes[nodeSum++]);

    while (tokens[idx].tkCodeVal == AND) { //loop till no &&
        nodes[nodeSum++] = dealToken(NULL, AND, "&&");

        nodes[nodeSum] = initialNode(EqExpNd, "<EqExp>", NULL, "");
        dealEqExp(nodes[nodeSum++]);
    }

    eliminateTree(LAndExp, nodes, nodeSum);
}