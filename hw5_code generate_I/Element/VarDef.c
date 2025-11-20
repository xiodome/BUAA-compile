#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//VarDef → Ident [ '[' ConstExp ']' ] | Ident [ '[' ConstExp ']' ] '=' InitVal //b, k
void dealVarDef(Node* VarDef) {
    dealToken(VarDef, IDENFR, tokens[idx].tkName);

    if (tokens[idx].tkCodeVal == LBRACK) {
        dealToken(VarDef, LBRACK, "[");

        Node* ConstExp = initialNode(ConstExpNd, "<ConstExp>", VarDef, "");
        dealConstExp(ConstExp);

        //error k
        if (tokens[idx].tkCodeVal != RBRACK) {
            VarDef->ndError = true;
            isError = true;
            setErrors(tokens[idx - 1].tkLine, 'k');
        } else {
            dealToken(VarDef, RBRACK, "]");
        }
    }    

    if (tokens[idx].tkCodeVal == ASSIGN) {
        dealToken(VarDef, ASSIGN, "=");

        Node* InitVal = initialNode(InitValNd, "<InitVal>", VarDef, "");
        dealInitVal(InitVal);
    }
}

int processVarDef(Node* VarDef, int NtTypeVal) {
    int i = 0;
    int ntTypeVal = NtTypeVal;
    char ntType[20] = {'I', 'n', 't', '\0'};
    if (ntTypeVal == STATICINT) strcpy(ntType, "StaticInt"); 
    char ntName[128];
    int size = 1; // 默认为1
    int** value = malloc(2 * sizeof(int*)); // 存初始值(全局变量要用)
    value[0] = malloc(10 * sizeof(int)); // 第一维存模式(0局部，1全局)
    value[0][0] = NORMALEXP;

    strcpy(ntName, VarDef->children[i]->content);
    processToken(VarDef->children[i++], "IDENFR"); 
    if (i != VarDef->childCount && strcmp(VarDef->children[i]->content, "[") == 0) {
        processToken(VarDef->children[i++], "LBRACK");
        ntTypeVal = (ntTypeVal == INT) ? INTARRAY : STATICINTARRAY;
        strcat(ntType, "Array");
        size = processConstExp(VarDef->children[i++]);
        if (VarDef->ndError == false) processToken(VarDef->children[i++], "RBRACK");
    }
    value[0][1] = size;
    value[1] = malloc((size + 10) * sizeof(int));
    for (int i = 0; i < size; i++) value[1][i] = 0; 

    // error b
    if (canVarDefined(ntName) == false) {
        int errorLine = tokens[VarDef->ndTkIdx].tkLine;
        setErrors(errorLine, 'b');
    } else {
        if (symbolTable->functionDefSize == 0) {
            setGlobalVar(ntTypeVal, ntType, ntName, size);
            value[0][0] = CONSTEXP;
        } else { // 记录局部变量的坐标
            int now = symbolTable->funcSymMap[symbolTable->functionDefSize - 1]->nowDepth;
            VarDef->locate[0] = now;
            VarDef->locate[1] = symbolTable->funcSymMap[symbolTable->functionDefSize - 1]->mapColSize[now];
            setLocalVar(ntTypeVal, ntType, ntName, size);
            if (NtTypeVal == STATICINT) value[0][0] = CONSTEXP;
            else value[0][0] = NORMALEXP;
        }
    }
    
    if (i != VarDef->childCount) {
        processToken(VarDef->children[i++], "ASSIGN");
        processInitVal(VarDef->children[i++], value);
    }

    if (isError == false && value[0][0] == CONSTEXP) {
        Notation* nt;
        FuncSymMap* map;
        if (symbolTable->functionDefSize == 0) nt = symbolTable->globalVars[symbolTable->globalVarSize - 1];
        else {
            map = symbolTable->funcSymMap[symbolTable->functionDefSize - 1];
            nt = map->ntMap[map->nowDepth][map->mapColSize[map->nowDepth] - 1];
        }
        int isAllzero = 1;
        for (int i = 0; i < size; i++) {
            if (value[1][i]) isAllzero = 0; 
            nt->value[i] = value[1][i];
        }
        nt->isAllZero = isAllzero;
    }

    free(value[0]);
    free(value[1]);
    free(value);
       
    return 0;
}

int LLVMVarDef(Node* VarDef) {
    Notation* nt = symbolTable->funcSymMap[funcDefIdx]->ntMap[VarDef->locate[0]][VarDef->locate[1]];
    if (nt->typeVal == STATICINT || nt->typeVal == STATICINTARRAY) {
        addFuncInside(VarDef, NO_JR, NO_LABEL, "StaticVarDef", LLVM__STATICVARDEF);
    } else addFuncInside(VarDef, NO_JR, NO_LABEL, "VarDef", LLVM__VARDEF);
    return 0;
}
