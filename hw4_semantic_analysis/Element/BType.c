#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//BType → 'int'
void dealBType(Node* Btype) {
    dealToken(Btype, INTTK, "int");
}

int processBType(Node* BType) {
    return processToken(BType->children[0], "INTTK");
}