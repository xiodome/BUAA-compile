#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//LOrExp → LAndExp | LOrExp '||' LAndExp // a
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

int processLOrExp(Node* LOrExp) {
    int i = 0;

    if (LOrExp->children[0]->type == LOrExpNd) {
        processLOrExp(LOrExp->children[i++]);
        processToken(LOrExp->children[i++], "OR");
        processLAndExp(LOrExp->children[i++]);
    } else processLAndExp(LOrExp->children[0]);

    return 0;
}