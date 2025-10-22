#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//ConstExp → AddExp
void dealConstExp(Node* ConstExp) {
    Node* AddExp = initialNode(AddExpNd, "<AddExp>", ConstExp, "");
    dealAddExp(AddExp);
}