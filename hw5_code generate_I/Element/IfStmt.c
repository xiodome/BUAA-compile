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
    int label1, label2, label3;
    FuncInside* IF_JR1 = NULL;
    FuncInside* IF_JR2 = NULL;
    FuncInside* IF_JR3 = NULL;
    
    for (; IfStmt->children[i]->type != CondNd; i++);
    addFuncInside(IfStmt->children[i], NO_JR, NO_LABEL, "IF_Cond", LLVM__IF_COND);
    IF_JR1 = addFuncInside(NULL, COND_JR, NO_LABEL, "IF_JR_COND", LLVM__IF_JR_COND);
    label1 = module->functions[funcDefIdx]->insidesSize;

    for (; IfStmt->children[i]->type != StmtNd; i++);
    LLVMStmt(IfStmt->children[i++]);
    IF_JR2 = addFuncInside(NULL, NOCOND_JR, NO_LABEL, "IF_JR_NOCOND", LLVM__IF_JR_NOCOND);
    label2 = module->functions[funcDefIdx]->insidesSize;

    if (i != IfStmt->childCount) { // 有else   
        for (; IfStmt->children[i]->type != StmtNd; i++);
        LLVMStmt(IfStmt->children[i]);  
        IF_JR3 = addFuncInside(NULL, NOCOND_JR, NO_LABEL, "IF_JR_NOCOND", LLVM__IF_JR_NOCOND);
        label3 = module->functions[funcDefIdx]->insidesSize;
    }

    addFuncInsideLabel(IF_JR1, label1);
    addFuncInsideLabel(IF_JR1, label2);
    if (IF_JR3) {
        addFuncInsideLabel(IF_JR3, label3);
        addFuncInsideLabel(IF_JR2, label3);
    } else addFuncInsideLabel(IF_JR2, label2);

    {   // 给标签不是下一个基本块的NO_COND加标签
        addFuncInsideLabel(IF_JR2, label2);
    }
    
    return 0;
}


    /*
    if (module->functions[funcDefIdx]->insides[module->functions[funcDefIdx]->insidesSize - 1]->typeVal != LLVM__RETURNSTMT
            && module->functions[funcDefIdx]->insides[module->functions[funcDefIdx]->insidesSize - 1]->typeVal != LLVM__BREAK_JR_NOCOND
            && module->functions[funcDefIdx]->insides[module->functions[funcDefIdx]->insidesSize - 1]->typeVal != LLVM__CONTINUE_JR_NOCOND
            && module->functions[funcDefIdx]->insides[module->functions[funcDefIdx]->insidesSize - 1]->typeVal != LLVM__LABEL_INSIDE)  
        IF_JR2 = addFuncInside(NULL, NOCOND_JR, NO_LABEL, "IF_JR_NOCOND", LLVM__IF_JR_NOCOND);

    label1 = module->functions[funcDefIdx]->insidesSize;

    if (i != IfStmt->childCount) { // 有else   
        for (; IfStmt->children[i]->type != StmtNd; i++);
        int start = module->functions[funcDefIdx]->insidesSize;
        LLVMStmt(IfStmt->children[i]);  
        int end = module->functions[funcDefIdx]->insidesSize; 
        if (module->functions[funcDefIdx]->insides[module->functions[funcDefIdx]->insidesSize - 1]->typeVal != LLVM__RETURNSTMT
            && module->functions[funcDefIdx]->insides[module->functions[funcDefIdx]->insidesSize - 1]->typeVal != LLVM__BREAK_JR_NOCOND
            && module->functions[funcDefIdx]->insides[module->functions[funcDefIdx]->insidesSize - 1]->typeVal != LLVM__CONTINUE_JR_NOCOND
            && module->functions[funcDefIdx]->insides[module->functions[funcDefIdx]->insidesSize - 1]->typeVal != LLVM__LABEL_INSIDE
            && start != end) 
            {IF_JR3 = addFuncInside(NULL, NOCOND_JR, NO_LABEL, "IF_JR_NOCOND", LLVM__IF_JR_NOCOND);
            label1++;}
    }    
    label2 = module->functions[funcDefIdx]->insidesSize;
    
*/