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
    if (tokens[idx].tkCodeVal == CONSTTK) return true;
    if (tokens[idx].tkCodeVal == STATICTK) return true;
    if ((idx + 2 < tokenCount) && 
    (tokens[idx].tkCodeVal == INTTK && tokens[idx + 1].tkCodeVal == IDENFR && tokens[idx + 2].tkCodeVal != LPARENT)) return true;
    return false;
}

bool isFuncDef() {
    if (tokens[idx].tkCodeVal == VOIDTK) return true;
    if ((idx + 2 < tokenCount) && 
    (tokens[idx].tkCodeVal == INTTK && tokens[idx + 1].tkCodeVal == IDENFR && tokens[idx + 2].tkCodeVal == LPARENT)) return true;
    return false;
}

bool isMainFuncDef() {
    if ((idx + 1 < tokenCount) && (tokens[idx].tkCodeVal == INTTK && tokens[idx + 1].tkCodeVal == MAINTK)) return true;
    return false;
}
/*--------------------------------------------END--------------------------------------------*/

//dealDecl
/*-------------------------------------------BEGIN-------------------------------------------*/
bool isConstDecl() {
    if (tokens[idx].tkCodeVal == CONSTTK) return true;
    return false;
}

bool isVarDecl() {
    if (tokens[idx].tkCodeVal == STATICTK || tokens[idx].tkCodeVal == INTTK) return true;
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
    if (tokens[idx].tkCodeVal == MULT || tokens[idx].tkCodeVal == DIV || tokens[idx].tkCodeVal == MOD) return true;
    return false;
}

//dealAddExp
bool isAddOp() {
    if (tokens[idx].tkCodeVal == PLUS || tokens[idx].tkCodeVal == MINU) return true;
    return false;
}

//dealRelExp
bool isRelOp() {
    if (tokens[idx].tkCodeVal == LSS || tokens[idx].tkCodeVal == LEQ || tokens[idx].tkCodeVal == GRE || tokens[idx].tkCodeVal == GEQ) return true;
    return false;
}

//dealEqExp
bool isEqOp() {
    if (tokens[idx].tkCodeVal == EQL || tokens[idx].tkCodeVal == NEQ) return true;
    return false;
}

//dealEmptyStmt
bool isExp() {
    if (tokens[idx].tkCodeVal == LPARENT || tokens[idx].tkCodeVal == IDENFR || tokens[idx].tkCodeVal == INTCON || isUnaryOp()) return true;
    return false;
}

//dealConstInitVal
bool isConstExp() {
    if (tokens[idx].tkCodeVal == LPARENT || tokens[idx].tkCodeVal == IDENFR || tokens[idx].tkCodeVal == INTCON || isUnaryOp()) return true;
    return false;
}

//dealForsStmt
bool isCond() {
    if (tokens[idx].tkCodeVal == LPARENT || tokens[idx].tkCodeVal == IDENFR || tokens[idx].tkCodeVal == INTCON || isUnaryOp()) return true;
    return false;
}

//dealUnaryExp
/*-------------------------------------------BEGIN-------------------------------------------*/
bool isUnaryOp() {
    if (isAddOp() || tokens[idx].tkCodeVal == NOT) return true;
    return false;
}

bool isPrimaryExp() {
    if (tokens[idx].tkCodeVal == LPARENT || tokens[idx].tkCodeVal == INTCON) return true;
    if ((idx + 1 < tokenCount) && (tokens[idx].tkCodeVal == IDENFR && tokens[idx + 1].tkCodeVal != LPARENT)) return true;
    return false;
}

bool isFuncUsed() {
    if ((idx + 1 < tokenCount) && (tokens[idx].tkCodeVal == IDENFR && tokens[idx + 1].tkCodeVal == LPARENT)) return true;
    return false;
}

bool isFuncRParams() {
    if (tokens[idx].tkCodeVal == LPARENT || tokens[idx].tkCodeVal == IDENFR || tokens[idx].tkCodeVal == INTCON || isUnaryOp()) return true;
    return false;
}

/*--------------------------------------------END--------------------------------------------*/


//dealStmt
/*-------------------------------------------BEGIN-------------------------------------------*/
bool isLValStmt() {
    if (tokens[idx].tkCodeVal == IDENFR && (idx + 1 < tokenCount)) {
        int i = idx + 1;
        while(tokens[i].tkCodeVal != SEMICN) {
            if (tokens[i].tkCodeVal == ASSIGN) return true;
            i++;
        }
    }
    return false;
}

//若是出现错误i且，stmt全空怎么办
bool isEmptyStmt() {
    if (tokens[idx].tkCodeVal == SEMICN || isUnaryOp() || tokens[idx].tkCodeVal == LPARENT || tokens[idx].tkCodeVal == INTCON) return true;
    if (tokens[idx].tkCodeVal != IDENFR) return false;
    if (tokens[idx].tkCodeVal == IDENFR && (idx + 1 < tokenCount)) {
        int i = idx + 1;
        while(tokens[i].tkCodeVal != SEMICN) {
            if (tokens[i].tkCodeVal == ASSIGN) return false;
            i++;
        }
    }
    return true;
}

bool isBlockStmt() {
    if (tokens[idx].tkCodeVal == LBRACE) return true;
    return false;
}

bool isIfStmt() {
    if (tokens[idx].tkCodeVal == IFTK) return true;
    return false;
}
 
bool isForsStmt() {
    if (tokens[idx].tkCodeVal == FORTK) return true;
    return false;
}

bool isBreakStmt() {
    if (tokens[idx].tkCodeVal == BREAKTK) return true;
    return false;
}

bool isContinueStmt() {
    if (tokens[idx].tkCodeVal == CONTINUETK) return true;
    return false;
}

bool isReturnStmt() {
    if (tokens[idx].tkCodeVal == RETURNTK) return true;
    return false;
}

bool isPrintfStmt() {
    if (tokens[idx].tkCodeVal == PRINTFTK) return true;
    return false;
}
/*--------------------------------------------END--------------------------------------------*/

