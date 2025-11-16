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

    strcpy(ntName, VarDef->children[i]->content);
    processToken(VarDef->children[i++], "IDENFR"); 
    if (i != VarDef->childCount && strcmp(VarDef->children[i]->content, "[") == 0) {
        processToken(VarDef->children[i++], "LBRACK");
        ntTypeVal = (ntTypeVal == INT) ? INTARRAY : STATICINTARRAY;
        strcat(ntType, "Array");
        processConstExp(VarDef->children[i++]);
        if (VarDef->ndError == false) processToken(VarDef->children[i++], "RBRACK");
    }

    // error b
    if (canVarDefined(ntName) == false) {
        int errorLine = tokens[VarDef->ndTkIdx].tkLine;
        setErrors(errorLine, 'b');
    } else {
        if (symbolTable->functionDefSize == 0) setGlobalVar(ntTypeVal, ntType, ntName);
        else setLocalVar(ntTypeVal, ntType, ntName);
    }
    
    if (i != VarDef->childCount) {
        processToken(VarDef->children[i++], "ASSIGN");
        processInitVal(VarDef->children[i++]);
    }
       
    return 0;
}
