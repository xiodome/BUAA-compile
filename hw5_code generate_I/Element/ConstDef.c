#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//ConstDef → Ident [ '[' ConstExp ']' ] '=' ConstInitVal  // b, k
void dealConstDef(Node* ConstDef) {
    dealToken(ConstDef, IDENFR, tokens[idx].tkName);

    if (tokens[idx].tkCodeVal == LBRACK) {
        dealToken(ConstDef, LBRACK, "[");

        Node* ConstExp = initialNode(ConstExpNd, "<ConstExp>", ConstDef, "");
        dealConstExp(ConstExp);

        //error k
        if (tokens[idx].tkCodeVal != RBRACK) {
            ConstDef->ndError = true;
            isError = true;
            setErrors(tokens[idx - 1].tkLine, 'k');
        } else {
            dealToken(ConstDef, RBRACK, "]");
        }       
    }

    dealToken(ConstDef, ASSIGN, "=");

    Node* ConstInitVal = initialNode(ConstInitValNd, "<ConstInitVal>", ConstDef, "");
    dealConstInitVal(ConstInitVal);
}

int processConstDef(Node* ConstDef, int NtTypeVal) {
    int i = 0;
    int ntTypeVal = NtTypeVal;
    char ntType[20] = {'C', 'o', 'n', 's', 't', 'I', 'n', 't', '\0'};
    char ntName[128];

    processToken(ConstDef->children[i], "IDENFR");
    strcpy(ntName, ConstDef->children[i++]->content);
    if (strcmp(ConstDef->children[i]->content, "[") == 0) {
        processToken(ConstDef->children[i++], "LBRACK");
        ntTypeVal = CONSTINTARRAY;
        strcat(ntType, "Array");
        processConstExp(ConstDef->children[i++]);
        if (ConstDef->ndError == false) processToken(ConstDef->children[i++], "RBRACK");
    }

    // error b
    if (canVarDefined(ntName) == false) {
        int errorLine = tokens[ConstDef->ndTkIdx].tkLine;
        setErrors(errorLine, 'b');
    } else {
        if (symbolTable->functionDefSize == 0) setGlobalVar(ntTypeVal, ntType, ntName);
        else setLocalVar(ntTypeVal, ntType, ntName);
    }

    processToken(ConstDef->children[i++], "ASSIGN");
    processConstInitVal(ConstDef->children[i++]);
    return 0;
}