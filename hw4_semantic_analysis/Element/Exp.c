#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//Exp → AddExp
void dealExp(Node* Exp) {
    Node* AddExp = initialNode(AddExpNd, "<AddExp>", Exp, "");
    dealAddExp(AddExp);
}

int processExp(Node* Exp) {
    processAddExp(Exp->children[0]);

    return 0;
}