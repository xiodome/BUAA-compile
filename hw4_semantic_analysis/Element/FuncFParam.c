#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//FuncFParam → BType Ident ['[' ']']
void dealFuncFParam(Node* FuncFParam) {
    Node* BType = initialNode(BTypeNd, "<BType>", FuncFParam, "");
    dealBType(BType);

    dealToken(FuncFParam, IDENFR, tokens[idx].tkName);

    if (tokens[idx].tkCode == LBRACK) {
        dealToken(FuncFParam, LBRACK, "[");

        //error k
        if (tokens[idx].tkCode != RBRACK) {
            isError = true;
            setErrors(tokens[idx - 1].tkLine, 'k');
            return;
        }
        dealToken(FuncFParam, RBRACK, "]");
    }
}