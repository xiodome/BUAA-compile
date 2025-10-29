#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//LOrExp → LAndExp | LOrExp '||' LAndExp
//LOrExp → LAndExp { '||' LAndExp }
void dealLOrExp(Node* LOrExp) {
    Node* nodes[256] = { NULL };
    int nodeSum = 0;

    nodes[nodeSum] = initialNode(LAndExpNd, "<LAndExp>", NULL, "");
    dealLAndExp(nodes[nodeSum++]);

    while (tokens[idx].tkCodeVal == OR) { //loop till no ||
        nodes[nodeSum++] = dealToken(NULL, OR, "||");

        nodes[nodeSum] = initialNode(LAndExpNd, "<LAndExp>", NULL, "");
        dealLAndExp(nodes[nodeSum++]);
    }

    eliminateTree(LOrExp, nodes, nodeSum);
}