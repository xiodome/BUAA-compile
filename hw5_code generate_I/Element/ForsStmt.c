#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//ForsStmt → 'for' '(' [ForStmt] ';' [Cond] ';' [ForStmt] ')' Stmt // h
void dealForsStmt(Node* ForsStmt) {
    dealToken(ForsStmt, FORTK, "for");

    dealToken(ForsStmt, LPARENT, "(");

    if (tokens[idx].tkCodeVal == IDENFR) {
        Node* ForStmt = initialNode(ForStmtNd, "<ForStmt>", ForsStmt, "");
        dealForStmt(ForStmt);
    }

    dealToken(ForsStmt, SEMICN, ";");

    if (isCond()) {
        Node* Cond = initialNode(CondNd, "<Cond>", ForsStmt, "");
        dealCond(Cond);
    }

    dealToken(ForsStmt, SEMICN, ";");

    if (tokens[idx].tkCodeVal == IDENFR) {
        Node* ForStmt = initialNode(ForStmtNd, "<ForStmt>", ForsStmt, "");
        dealForStmt(ForStmt);
    }

    dealToken(ForsStmt, RPARENT, ")");

    Node* Stmt = initialNode(StmtNd, "<Stmt>", ForsStmt, "");
    dealStmt(Stmt);
}

int processForsStmt(Node* ForsStmt) {
    int i = 0;
    processToken(ForsStmt->children[i++], "FORTK");
    if (i >= ForsStmt->childCount) return 0;
    processToken(ForsStmt->children[i++], "LPARENT");
    if (i >= ForsStmt->childCount) return 0;
    if (ForsStmt->children[i]->type == ForStmtNd) processForStmt(ForsStmt->children[i++]);
    if (i >= ForsStmt->childCount) return 0;
    processToken(ForsStmt->children[i++], "SEMICN");
    if (i >= ForsStmt->childCount) return 0;
    if (ForsStmt->children[i]->type == CondNd) processCond(ForsStmt->children[i++]);
    if (i >= ForsStmt->childCount) return 0;
    processToken(ForsStmt->children[i++], "SEMICN");
    if (i >= ForsStmt->childCount) return 0;
    if (ForsStmt->children[i]->type == ForStmtNd) processForStmt(ForsStmt->children[i++]);
    if (i >= ForsStmt->childCount) return 0;
    processToken(ForsStmt->children[i++], "RPARENT");
    if (i >= ForsStmt->childCount) return 0;
    loopDepth++;
    processStmt(ForsStmt->children[i++]);
    loopDepth--;

    return 0;
}

//ForsStmt → 'for' '(' [ForStmt] ';' [Cond] ';' [ForStmt] ')' Stmt
int LLVMForsStmt(Node* ForsStmt) {
    int format = getForFormat(ForsStmt);
    int label1, label2, labelContinue = -1;
    FuncInside* FOR_JR1 = NULL;
    FuncInside* FOR_JR2 = NULL;
    int start, end;

    if (format & 4) { // 有 ForStmt_1
        addFuncInside(ForsStmt->children[2], NO_JR, NO_LABEL, "ForStmt_1", LLVM__FOR_STMT_1);
    }
    if (format & 2) { // 有 Cond
        label2 = module->functions[funcDefIdx]->insidesSize;
        labelContinue = label2;
        addFuncInside(ForsStmt->children[3 + format / 4], NO_JR, NO_LABEL, "FOR_Cond", LLVM__FOR_COND);    
        FOR_JR1 = addFuncInside(NULL, COND_JR, NO_LABEL, "FOR_JR_COND", LLVM__FOR_JR_COND);
    } else label2 = module->functions[funcDefIdx]->insidesSize;

    start = module->functions[funcDefIdx]->insidesSize;
    if (labelContinue == -1) labelContinue = start;
    LLVMStmt(ForsStmt->children[ForsStmt->childCount - 1]);
    end = module->functions[funcDefIdx]->insidesSize - 1;

    if (format & 1) { // 有 ForStmt_2
        labelContinue = module->functions[funcDefIdx]->insidesSize;
        addFuncInside(ForsStmt->children[4 + format / 3], NO_JR, NO_LABEL, "ForStmt_2", LLVM__FOR_STMT_2);
    }

    FOR_JR2 = addFuncInside(NULL, NOCOND_JR, NO_LABEL, "FOR_JR_NOCOND", LLVM__FOR_JR_NOCOND);
    label1 = module->functions[funcDefIdx]->insidesSize;
    
    if (FOR_JR1) addFuncInsideLabel(FOR_JR1, label1);
    addFuncInsideLabel(FOR_JR2, label2);

    // 回填 label 到 break 和 continue 中
    for (int i = start; i <= end; i++) {
        if (strcmp(module->functions[funcDefIdx]->insides[i]->content, "BREAK_JR_NOCOND") == 0)
            addFuncInsideLabel(module->functions[funcDefIdx]->insides[i], label1);
        if (strcmp(module->functions[funcDefIdx]->insides[i]->content, "CONTINUE_JR_NOCOND") == 0)
            addFuncInsideLabel(module->functions[funcDefIdx]->insides[i], labelContinue);
    }

    return 0;
}

//记录该for循环类型 0x000 从左往右对应三个参数是否存在
int getForFormat(Node* ForsStmt) {
    if (ForsStmt->childCount == 9) return 7; //0x111;
    else if (ForsStmt->childCount == 8) {   // 缺一个
        if (ForsStmt->children[2]->type != ForStmtNd) return 3; //0x011
        else if (ForsStmt->children[4]->type != CondNd) return 5; //0x101
        else if (ForsStmt->children[6]->type != ForStmtNd) return 6; //0x110
        else printf("ForsStmt:lack 1, but wrong!\n");
    } else if (ForsStmt->childCount == 7) { // 缺两个
        if (ForsStmt->children[2]->type == ForStmtNd) return 4; //0x100
        else if (ForsStmt->children[3]->type == CondNd) return 2; //0x010
        else if (ForsStmt->children[4]->type == ForStmtNd) return 1; //0x001
        else printf("ForsStmt:lack 2, but wrong!\n");
    } else if (ForsStmt->childCount == 6) return 0;
    else printf("ForsStmt:what the fuck?\n");
    return -1;
}