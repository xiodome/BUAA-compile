#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//FuncFParam → BType Ident ['[' ']'] // b, k
void dealFuncFParam(Node* FuncFParam) {
    Node* BType = initialNode(BTypeNd, "<BType>", FuncFParam, "");
    dealBType(BType);

    dealToken(FuncFParam, IDENFR, tokens[idx].tkName);

    if (tokens[idx].tkCodeVal == LBRACK) {
        dealToken(FuncFParam, LBRACK, "[");

        //error k
        if (tokens[idx].tkCodeVal != RBRACK) {
            FuncFParam->ndError = true;
            isError = true;
            setErrors(tokens[idx - 1].tkLine, 'k');
            return;
        }
        dealToken(FuncFParam, RBRACK, "]");
    }
}

int processFuncFParam(Node* FuncFParam) {
    int i = 0;
    int NtTypeVal = EMPTY;
    char NtType[20] = {'I', 'n', 't', '\0'};
    char NtName[128];
    int Size = 1;
    if (processBType(FuncFParam->children[i++]) == INTTK) NtTypeVal = INT;
    processToken(FuncFParam->children[i], "IDENFR");
    strcpy(NtName, FuncFParam->children[i++]->content);
    if (i != FuncFParam->childCount && strcmp(FuncFParam->children[i]->content, "[") == 0) {
        processToken(FuncFParam->children[i++], "LBRACK");
        NtTypeVal = INTARRAY;
        strcat(NtType, "Array");
        Size = 128; //不确定
        if (FuncFParam->ndError == false) processToken(FuncFParam->children[i++], "RBRACK");
    }

    // error b
    if (canVarDefined(NtName) == false) {
        int errorLine = tokens[FuncFParam->ndTkIdx].tkLine;
        setErrors(errorLine, 'b');
    } else {
        setLocalVar(NtTypeVal, NtType, NtName, Size);
    }

    return 0;
}