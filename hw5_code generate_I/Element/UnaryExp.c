#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//UnaryExp → PrimaryExp | Ident '(' [FuncRParams] ')' | UnaryOp UnaryExp // c, d, e, j
void dealUnaryExp(Node* UnaryExp) {
    if (isPrimaryExp()) {
        Node* PrimaryExp = initialNode(PrimaryExpNd, "<PrimaryExp>", UnaryExp, "");
        dealPrimaryExp(PrimaryExp);
    } else if (isFuncUsed()) {
        
        dealToken(UnaryExp, IDENFR, tokens[idx].tkName);

        dealToken(UnaryExp, LPARENT, "(");

        if (isFuncRParams()) {
            Node* FuncRParams = initialNode(FuncRParamsNd, "<FuncRParams>", UnaryExp, "");
            dealFuncRParams(FuncRParams);
        }

        //error j
        if (tokens[idx].tkCodeVal != RPARENT) {
            UnaryExp->ndError = true;
            isError = true;
            setErrors(tokens[idx - 1].tkLine, 'j');
            return;
        } 

        dealToken(UnaryExp, RPARENT, ")");
    } else if (isUnaryOp()) {
        Node* UnaryOp = initialNode(UnaryOpNd, "<UnaryOp>", UnaryExp, "");
        dealUnaryOp(UnaryOp);

        Node* TempUnaryExp = initialNode(UnaryExpNd, "<UnaryExp>", UnaryExp, "");
        dealUnaryExp(TempUnaryExp);
    } else {
        printf("unkown UnaryExp type! idx:%d\n", idx);
    }
}

int processUnaryExp(Node* UnaryExp, int* Mode) {
    int i = 0;
    int unaryExpType = EMPTY;

    if (UnaryExp->children[0]->type == PrimaryExpNd) unaryExpType = processPrimaryExp(UnaryExp->children[0], Mode);
    else if (strcmp(UnaryExp->children[0]->TkCode, "IDENFR") == 0) {
        char funcName[128];
        int funcFParamsCount = -1, funcRParamsCount = 0;
        int funcRParamsTypeVal[128]; //存放实参类型
        strcpy(funcName, UnaryExp->children[i]->content);
        processToken(UnaryExp->children[i++], "IDENFR");

        // error c
        int funcIdx = hasFunc(funcName);
        if (funcIdx != DONTHASFUNC && funcIdx != HASGLOBALVAR) {
            if (funcIdx == GETINTFUNC) funcFParamsCount = 0;
            else {
                funcFParamsCount = symbolTable->functionDefs[funcIdx]->funcFParamsCount;
                unaryExpType = symbolTable->functionDefs[funcIdx]->typeVal;
                if (unaryExpType == INTFUNC) unaryExpType = INT;
                else if (unaryExpType == VOIDFUNC) unaryExpType = EMPTY;
            }
        } else {
            int errorLine = tokens[UnaryExp->ndTkIdx].tkLine;
            setErrors(errorLine, 'c');
        }

        processToken(UnaryExp->children[i++], "LPARENT");
        if (i != UnaryExp->childCount && UnaryExp->children[i]->type == FuncRParamsNd) {
            funcRParamsCount = processFuncRParams(UnaryExp->children[i++], funcRParamsTypeVal);
        }
        if (UnaryExp->ndError == false) processToken(UnaryExp->children[i++], "RPARENT");

        // error d
        if (funcFParamsCount != funcRParamsCount && funcFParamsCount != -1) {
            int errorLine = tokens[UnaryExp->ndTkIdx].tkLine;
            setErrors(errorLine, 'd');
        }
       
        if (funcFParamsCount == funcRParamsCount && funcFParamsCount) { //参数相等且不为0
            FuncSymMap* func = symbolTable->funcSymMap[funcIdx];
            int funcFParamsTypeVal[128];
            for (int i = 0; i < funcFParamsCount; i++) {
                if (func->ntMap[0][i]->typeVal == INTARRAY || func->ntMap[0][i]->typeVal == STATICINTARRAY || func->ntMap[0][i]->typeVal == CONSTINTARRAY) funcFParamsTypeVal[i] = ARRAY;
                else if (func->ntMap[0][i]->typeVal == INT || func->ntMap[0][i]->typeVal == STATICINT || func->ntMap[0][i]->typeVal == CONSTINT) funcFParamsTypeVal[i] = INT;
            }
            bool isErrorE = false;
            for (int i = 0; i < funcFParamsCount; i++) {
                if (funcFParamsTypeVal[i] != funcRParamsTypeVal[i]) {
                    isErrorE = true;
                    break;
                }
            }
            // error e
            if (isErrorE) {
                int errorLine = tokens[UnaryExp->ndTkIdx].tkLine;
                setErrors(errorLine, 'e');
            }
        }
        
    } else {
        int Op = 
            (strcmp(UnaryExp->children[i]->content, "+") == 0) ? PLUS : 
            (strcmp(UnaryExp->children[i]->content, "-") == 0) ? MINU : NOT;
        processUnaryOp(UnaryExp->children[i++]);
        unaryExpType = processUnaryExp(UnaryExp->children[i++], Mode);
        
        if (Mode[0] == CONSTEXP) {
            if (Op == MINU) Mode[1] = -Mode[1]; // 取负
            else if(Op == PLUS) ;
            else printf("there shouldn't have NOT! From UnaryExp\n");
        }
    }

    return unaryExpType;
}