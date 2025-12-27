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
    int label1, label2, label3, label4;
    FuncInside* FOR_JR1 = NULL;
    FuncInside* FOR_JR2 = NULL;
    FuncInside* FOR_JR3 = NULL;
    FuncInside* FOR_JR4 = NULL;
    int start, end;

    // 有 ForStmt_1
    if (format & 4) addFuncInside(ForsStmt->children[2], NO_JR, NO_LABEL, "ForStmt_1", LLVM__FOR_STMT_1); 
    FOR_JR1 = addFuncInside(NULL, NOCOND_JR, NO_LABEL, "FOR_JR_NOCOND", LLVM__FOR_JR_NOCOND);
    label1 = module->functions[funcDefIdx]->insidesSize;

    // 有 Cond
    if (format & 2) {
        addFuncInside(ForsStmt->children[3 + format / 4], NO_JR, NO_LABEL, "FOR_Cond", LLVM__FOR_COND);  
        FOR_JR2 = addFuncInside(NULL, COND_JR, NO_LABEL, "FOR_JR_COND", LLVM__FOR_JR_COND);
    } else FOR_JR2 = addFuncInside(NULL, NOCOND_JR, NO_LABEL, "FOR_JR_NOCOND", LLVM__FOR_JR_NOCOND);
    label2 = module->functions[funcDefIdx]->insidesSize;

    start = module->functions[funcDefIdx]->insidesSize;
    LLVMStmt(ForsStmt->children[ForsStmt->childCount - 1]);
    end =  module->functions[funcDefIdx]->insidesSize;
    FOR_JR3 = addFuncInside(NULL, NOCOND_JR, NO_LABEL, "FOR_JR_NOCOND", LLVM__FOR_JR_NOCOND);
    label3 = module->functions[funcDefIdx]->insidesSize;

    // 有 ForStmt_2
    if (format & 1) addFuncInside(ForsStmt->children[4 + format / 3], NO_JR, NO_LABEL, "ForStmt_2", LLVM__FOR_STMT_2); 
    FOR_JR4 = addFuncInside(NULL, NOCOND_JR, NO_LABEL, "FOR_JR_NOCOND", LLVM__FOR_JR_NOCOND);
    label4 = module->functions[funcDefIdx]->insidesSize;
    
    addFuncInsideLabel(FOR_JR1, label1);
    addFuncInsideLabel(FOR_JR2, label2);
    if (format & 2) addFuncInsideLabel(FOR_JR2, label4);
    addFuncInsideLabel(FOR_JR3, label3);
    addFuncInsideLabel(FOR_JR4, label1);

    {   // 给标签不是下一个基本块的NO_COND加标签
        addFuncInsideLabel(FOR_JR4, label4);
    }

    for (int i = start; i < end; i++) {
        if (module->functions[funcDefIdx]->insides[i]->typeVal == LLVM__BREAK_JR_NOCOND)
            { addFuncInsideLabel(module->functions[funcDefIdx]->insides[i], label4);
            addFuncInsideLabel(module->functions[funcDefIdx]->insides[i], i + 1); }
        if (module->functions[funcDefIdx]->insides[i]->typeVal == LLVM__CONTINUE_JR_NOCOND)
            { addFuncInsideLabel(module->functions[funcDefIdx]->insides[i], label3);
            addFuncInsideLabel(module->functions[funcDefIdx]->insides[i], i + 1); }
    }

    // 中端优化
    FOR_JR2->loopType = LOOP_HEAD;  // 循环开始所在块
    FOR_JR4->loopType = LOOP_TAIL;  // 循环结束所在块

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
