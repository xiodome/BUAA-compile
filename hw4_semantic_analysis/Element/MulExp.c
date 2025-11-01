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

int processMulExp(Node* MulExp) { //返回类型
    int i = 0;
    char TkCode[20];
    int mulExpType = EMPTY;

    if (MulExp->children[0]->type == MulExpNd) {
        mulExpType = processMulExp(MulExp->children[i++]);
        if (strcmp(MulExp->children[i]->content, "*") == 0) strcpy(TkCode, "MULT");
        else if (strcmp(MulExp->children[i]->content, "/") == 0) strcpy(TkCode, "DIV");
        else strcpy(TkCode, "MOD");
        processToken(MulExp->children[i++], TkCode);
        if (processUnaryExp(MulExp->children[i++]) != mulExpType) mulExpType = EMPTY; //保证类型相同
    } else mulExpType = processUnaryExp(MulExp->children[0]);

    return mulExpType;
}