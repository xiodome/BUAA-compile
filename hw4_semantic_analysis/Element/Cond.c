#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//Cond → LOrExp
void dealCond(Node* Cond) {
    Node* LOrExp = initialNode(LOrExpNd, "<LOrExp>", Cond, "");
    dealLOrExp(LOrExp);
}