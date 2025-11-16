#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//ConstExp → AddExp
void dealConstExp(Node* ConstExp) {
    Node* AddExp = initialNode(AddExpNd, "<AddExp>", ConstExp, "");
    dealAddExp(AddExp);
}

int processConstExp(Node* ConstExp) {
    processAddExp(ConstExp->children[0]);

    return 0;
}