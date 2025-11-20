#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//IfStmt → 'if' '(' Cond ')' Stmt [ 'else' Stmt ] // j
void dealIfStmt(Node* IfStmt) {
    dealToken(IfStmt, IFTK, "if");

    dealToken(IfStmt, LPARENT, "(");

    Node* Cond = initialNode(CondNd, "<Cond>", IfStmt, "");
    dealCond(Cond);

    //error j
    if (tokens[idx].tkCodeVal != RPARENT) {
        IfStmt->ndError = true;
        isError = true;
        setErrors(tokens[idx - 1].tkLine, 'j');
    } else {
        dealToken(IfStmt, RPARENT, ")");
    }

    Node* Stmt = initialNode(StmtNd, "<Stmt>", IfStmt, "");
    dealStmt(Stmt);

    if (tokens[idx].tkCodeVal == ELSETK) {
        dealToken(IfStmt, ELSETK, "else");

        Node* Stmt = initialNode(StmtNd, "<Stmt>", IfStmt, "");
        dealStmt(Stmt);
    }
}

int processIfStmt(Node* IfStmt) {
    int i = 0;
    processToken(IfStmt->children[i++], "IFTK");
    processToken(IfStmt->children[i++], "LPARENT");
    processCond(IfStmt->children[i++]);
    if (IfStmt->ndError == false) processToken(IfStmt->children[i++], "RPARENT");
    processStmt(IfStmt->children[i++]);
    if (i != IfStmt->childCount && strcmp(IfStmt->children[i]->content, "else") == 0) {
        processToken(IfStmt->children[i++], "ELSETK");
        processStmt(IfStmt->children[i++]);
    }

    return 0;
}

int LLVMIfStmt(Node* IfStmt) {
    int i = 0;
    int label1, label2;
    FuncInside* IF_JR1 = NULL;
    FuncInside* IF_JR2 = NULL;

    for (; IfStmt->children[i]->type != CondNd; i++);
    addFuncInside(IfStmt->children[i], NO_JR, NO_LABEL, "IF_Cond", LLVM__IF_COND);
    
    IF_JR1 = addFuncInside(NULL, COND_JR, NO_LABEL, "IF_JR_COND", LLVM__IF_JR_COND);
    for (; IfStmt->children[i]->type != StmtNd; i++);
    LLVMStmt(IfStmt->children[i++]);
    label1 = module->functions[funcDefIdx]->insidesSize;

    if (i != IfStmt->childCount) { // 有else
        label1++;
        IF_JR2 = addFuncInside(NULL, NOCOND_JR, NO_LABEL, "IF_JR_NOCOND", LLVM__IF_JR_NOCOND);
        for (; IfStmt->children[i]->type != StmtNd; i++);
        LLVMStmt(IfStmt->children[i]);
        label2 = module->functions[funcDefIdx]->insidesSize;
    }    

    addFuncInsideLabel(IF_JR1, label1);
    if (IF_JR2) addFuncInsideLabel(IF_JR2, label2);

    return 0;
}
