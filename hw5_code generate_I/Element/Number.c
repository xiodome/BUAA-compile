#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//Number → IntConst
void dealNumber(Node* Number) {
    dealToken(Number, INTCON, tokens[idx].tkName);
}

int processNumber(Node* Number) {
    processToken(Number->children[0], "INTCON");
    int number = atoi(Number->content);
    return number;
}
