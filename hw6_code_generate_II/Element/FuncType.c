#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//FuncType → 'void' | 'int'
void dealFuncType(Node* FuncType) {
    if (tokens[idx].tkCodeVal ==VOIDTK) {
        dealToken(FuncType, VOIDTK, "void");
    } else if (tokens[idx].tkCodeVal == INTTK) {
        dealToken(FuncType, INTTK, "int");
    } else {
        printf ("unknown FuncType type! idx:%d\n", idx);
    }
}

int processFuncType(Node* FuncType) {
    if (strcmp(FuncType->children[0]->content, "void") == 0) return VOIDFUNC;
    else return INTFUNC;
}