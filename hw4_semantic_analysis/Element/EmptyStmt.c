#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//EmptyStmt → [Exp] ';'
void dealEmptyStmt(Node* EmptyStmt) {
    if (isExp()) {
        Node* Exp = initialNode(ExpNd, "<Exp>", EmptyStmt, "");
        dealExp(Exp);
    }
    
    //error i
    if (tokens[idx].tkCode != SEMICN) {
        isError = true;
        setErrors(tokens[idx - 1].tkLine, 'i');
        return;
    }
    dealToken(EmptyStmt, SEMICN, ";");
}