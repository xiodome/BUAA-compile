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

int processRelExp(Node* RelExp) {
    int i = 0;
    char TkCode[20];
    int Mode[2] = {NORMALEXP, 0};

    if (RelExp->children[0]->type == RelExpNd) {
        processRelExp(RelExp->children[i++]);
        if (strcmp(RelExp->children[i]->content, ">") == 0) strcpy(TkCode, "GRE");
        else if (strcmp(RelExp->children[i]->content, "<") == 0) strcpy(TkCode, "LSS");
        else if (strcmp(RelExp->children[i]->content, "<=") == 0) strcpy(TkCode, "LEQ");
        else strcpy(TkCode, "GEQ");
        processToken(RelExp->children[i++], TkCode);
        processAddExp(RelExp->children[i++], Mode);
    } else processAddExp(RelExp->children[0], Mode);

    return 0;
}