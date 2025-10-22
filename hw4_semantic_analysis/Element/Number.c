#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//Number → IntConst
void dealNumber(Node* Number) {
    dealToken(Number, INTCON, tokens[idx].tkName);
}
