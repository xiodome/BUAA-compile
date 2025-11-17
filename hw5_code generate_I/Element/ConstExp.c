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
    int value[2] = {CONSTEXP, 0};   // 第一个值是模式， 第二个值用来存返回值
    processAddExp(ConstExp->children[0], value);
    return value[1];
}