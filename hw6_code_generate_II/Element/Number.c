#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//Number → IntConst
void dealNumber(Node* Number) {
    dealToken(Number, INTCON, tokens[idx].tkName);
}

int processNumber(Node* Number, int* Mode) {
    processToken(Number->children[0], "INTCON");
    Mode[1] = atoi(Number->children[0]->content); // 返回值
    return 0;
}

int LLVMNumber(Node* Number, int* Mode) {
    Mode[0] = SOURCE_CONSTNUM;
    if (strcmp(Number->children[0]->content, "2147483648") == 0) Mode[1] = 23373273; // magicNumber
    else Mode[1] = atoi(Number->children[0]->content); // 返回值
    return 0;
}
