#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//Exp → AddExp
void dealExp(Node* Exp) {
    Node* AddExp = initialNode(AddExpNd, "<AddExp>", Exp, "");
    dealAddExp(AddExp);
}

int processExp(Node* Exp, int* Mode) {
    return processAddExp(Exp->children[0], Mode);
}

int LLVMExp(Node* Exp, int* Mode) {
    LLVMAddExp(Exp->children[0], Mode);
    return 0;
}