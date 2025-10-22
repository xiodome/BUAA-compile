#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//FuncType → 'void' | 'int'
void dealFuncType(Node* FuncType) {
    if (tokens[idx].tkCode ==VOIDTK) {
        dealToken(FuncType, VOIDTK, "void");
    } else if (tokens[idx].tkCode == INTTK) {
        dealToken(FuncType, INTTK, "int");
    } else {
        printf ("unknown FuncType type! idx:%d\n", idx);
    }
}