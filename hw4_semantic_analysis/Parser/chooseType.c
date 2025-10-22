#include<stdlib.h>
#include<string.h>
#include<stdio.h>
#include<stdbool.h>

#include"../global.h"

int hasContent(int Type) {
    return (Type == TokenNd || Type == BTypeNd || Type == FuncTypeNd || Type == NumberNd 
        || Type == UnaryOpNd || Type == BreakStmtNd || Type == ContinueStmtNd);
}

//dealCompUnit
/*-------------------------------------------BEGIN-------------------------------------------*/
bool isDecl() {
    if (tokens[idx].tkCode == CONSTTK) return true;
    if (tokens[idx].tkCode == STATICTK) return true;
    if ((idx + 2 < tokenCount) && 
    (tokens[idx].tkCode == INTTK && tokens[idx + 1].tkCode == IDENFR && tokens[idx + 2].tkCode != LPARENT)) return true;
    return false;
}

bool isFuncDef() {
    if (tokens[idx].tkCode == VOIDTK) return true;
    if ((idx + 2 < tokenCount) && 
    (tokens[idx].tkCode == INTTK && tokens[idx + 1].tkCode == IDENFR && tokens[idx + 2].tkCode == LPARENT)) return true;
    return false;
}

bool isMainFuncDef() {
    if ((idx + 1 < tokenCount) && (tokens[idx].tkCode == INTTK && tokens[idx + 1].tkCode == MAINTK)) return true;
    return false;
}
/*--------------------------------------------END--------------------------------------------*/

//dealDecl
/*-------------------------------------------BEGIN-------------------------------------------*/
bool isConstDecl() {
    if (tokens[idx].tkCode == CONSTTK) return true;
    return false;
}

bool isVarDecl() {
    if (tokens[idx].tkCode == STATICTK || tokens[idx].tkCode == INTTK) return true;
    return false;
}
/*--------------------------------------------END--------------------------------------------*/

bool isStmt() {
    if (isLValStmt() || isEmptyStmt() || isBlockStmt() || isIfStmt() || isForsStmt() 
    || isBreakStmt() || isContinueStmt() || isReturnStmt() || isPrintfStmt()) return true;
    return false;
}

//dealMulExp
bool isMulOp() {
    if (tokens[idx].tkCode == MULT || tokens[idx].tkCode == DIV || tokens[idx].tkCode == MOD) return true;
    return false;
}

//dealAddExp
bool isAddOp() {
    if (tokens[idx].tkCode == PLUS || tokens[idx].tkCode == MINU) return true;
    return false;
}

//dealRelExp
bool isRelOp() {
    if (tokens[idx].tkCode == LSS || tokens[idx].tkCode == LEQ || tokens[idx].tkCode == GRE || tokens[idx].tkCode == GEQ) return true;
    return false;
}

//dealEqExp
bool isEqOp() {
    if (tokens[idx].tkCode == EQL || tokens[idx].tkCode == NEQ) return true;
    return false;
}

//dealEmptyStmt
bool isExp() {
    if (tokens[idx].tkCode == LPARENT || tokens[idx].tkCode == IDENFR || tokens[idx].tkCode == INTCON || isUnaryOp()) return true;
    return false;
}

//dealConstInitVal
bool isConstExp() {
    if (tokens[idx].tkCode == LPARENT || tokens[idx].tkCode == IDENFR || tokens[idx].tkCode == INTCON || isUnaryOp()) return true;
    return false;
}

//dealForsStmt
bool isCond() {
    if (tokens[idx].tkCode == LPARENT || tokens[idx].tkCode == IDENFR || tokens[idx].tkCode == INTCON || isUnaryOp()) return true;
    return false;
}

//dealUnaryExp
/*-------------------------------------------BEGIN-------------------------------------------*/
bool isUnaryOp() {
    if (isAddOp() || tokens[idx].tkCode == NOT) return true;
    return false;
}

bool isPrimaryExp() {
    if (tokens[idx].tkCode == LPARENT || tokens[idx].tkCode == INTCON) return true;
    if ((idx + 1 < tokenCount) && (tokens[idx].tkCode == IDENFR && tokens[idx + 1].tkCode != LPARENT)) return true;
    return false;
}

bool isFuncUsed() {
    if ((idx + 1 < tokenCount) && (tokens[idx].tkCode == IDENFR && tokens[idx + 1].tkCode == LPARENT)) return true;
    return false;
}

bool isFuncRParams() {
    if (tokens[idx].tkCode == LPARENT || tokens[idx].tkCode == IDENFR || tokens[idx].tkCode == INTCON || isUnaryOp()) return true;
    return false;
}

/*--------------------------------------------END--------------------------------------------*/


//dealStmt
/*-------------------------------------------BEGIN-------------------------------------------*/
bool isLValStmt() {
    if (tokens[idx].tkCode == IDENFR && (idx + 1 < tokenCount)) {
        int i = idx + 1;
        while(tokens[i].tkCode != SEMICN) {
            if (tokens[i].tkCode == ASSIGN) return true;
            i++;
        }
    }
    return false;
}

//若是出现错误i且，stmt全空怎么办
bool isEmptyStmt() {
    if (tokens[idx].tkCode == SEMICN || isUnaryOp() || tokens[idx].tkCode == LPARENT || tokens[idx].tkCode == INTCON) return true;
    if (tokens[idx].tkCode != IDENFR) return false;
    if (tokens[idx].tkCode == IDENFR && (idx + 1 < tokenCount)) {
        int i = idx + 1;
        while(tokens[i].tkCode != SEMICN) {
            if (tokens[i].tkCode == ASSIGN) return false;
            i++;
        }
    }
    return true;
}

bool isBlockStmt() {
    if (tokens[idx].tkCode == LBRACE) return true;
    return false;
}

bool isIfStmt() {
    if (tokens[idx].tkCode == IFTK) return true;
    return false;
}
 
bool isForsStmt() {
    if (tokens[idx].tkCode == FORTK) return true;
    return false;
}

bool isBreakStmt() {
    if (tokens[idx].tkCode == BREAKTK) return true;
    return false;
}

bool isContinueStmt() {
    if (tokens[idx].tkCode == CONTINUETK) return true;
    return false;
}

bool isReturnStmt() {
    if (tokens[idx].tkCode == RETURNTK) return true;
    return false;
}

bool isPrintfStmt() {
    if (tokens[idx].tkCode == PRINTFTK) return true;
    return false;
}
/*--------------------------------------------END--------------------------------------------*/

