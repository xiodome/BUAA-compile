#ifndef ELEMENT_H
#define ELEMENT_H

#define NORMALEXP 0
#define CONSTEXP 1

//Token.c
Node* dealToken(Node* father, int TkCode, char* NdContent);
int processToken(Node* token, char* expectTkCode);

//CompUnit.c
void dealCompUnit(Node* CompUnit);
int processCompUnit(Node* CompUnit);
int LLVMCompUnit(Node* CompUnit);

//Decl.c
void dealDecl(Node* Decl);
int processDecl(Node* Decl);
int LLVMDecl(Node* Decl);

//ConstDecl.c
void dealConstDecl(Node* ConstDecl);
int processConstDecl(Node* ConstDecl);
int LLVMConstDecl(Node* ConstDecl);

//Btype.c
void dealBType(Node* Btype);
int processBType(Node* BType);

//ConstDef.c
void dealConstDef(Node* ConstDef);
int processConstDef(Node* ConstDef, int NtTypeVal);
int LLVMConstDef(Node* ConstDef);

//ConstInitVal.c
void dealConstInitVal(Node* ConstInitVal);
int processConstInitVal(Node* ConstInitVal, int* Values);

//VarDecl.c
void dealVarDecl(Node* VarDecl);
int processVarDecl(Node* VarDecl);
int LLVMVarDecl(Node* VarDecl);

//VarDef.c
void dealVarDef(Node* VarDef);
int processVarDef(Node* VarDef, int NtTypeVal);
int LLVMVarDef(Node* VarDef);

//InitVal.c
void dealInitVal(Node* InitVal);
int processInitVal(Node* InitVal, int** Values);

//FuncDef.c
void dealFuncDef(Node* FuncDef);
int processFuncDef(Node* FuncDef);
int LLVMFuncDef(Node* FuncDef);

//MainFuncDef.c
void dealMainFuncDef(Node* MainFuncDef);
int processMainFuncDef(Node* MainFuncDef);
int LLVMMainFuncDef(Node* MainFuncDef);

//FuncType.c
void dealFuncType(Node* FuncType);
int processFuncType(Node* FuncType);

//FuncFParams.c
void dealFuncFParams(Node* FuncFParams);
int processFuncFParams(Node* FuncFRarams);
int LLVMFuncFParams(Node* FuncFParams, FuncInside** FParamsInside);

//FuncFParam.c
void dealFuncFParam(Node* FuncFParam);
int processFuncFParam(Node* FuncFRaram);
int LLVMFuncFParam(Node* FuncFParam, FuncInside* FParamInside, int aramIdx);

//Block.c
void dealBlock(Node* Block);
int processBlock(Node* Block, bool needUpdateDepth);
int LLVMBlock(Node* Block, FuncInside** FParamsInside);

//BlockItem.c
void dealBlockItem(Node* BlockItem);
int processBlockItem(Node* BlockItem);
int LLVMBlockItem(Node* BlockItem);

//Stmt.c
void dealStmt(Node* Stmt);
int processStmt(Node* Stmt);
int LLVMStmt(Node* Stmt);

//LValStmt.c
void dealLValStmt(Node* LValStmt);
int processLValStmt(Node* LValStmt);
int LLVMLValStmt(Node* LValStmt);

//EmptyStmt.c
void dealEmptyStmt(Node* EmptyStmt);
int processEmptyStmt(Node* EmptyStmt);
int LLVMEmptyStmt(Node* EmptyStmt);

//BlockStmt.c
void dealBlockStmt(Node* BlockStmt);
int processBlockStmt(Node* BlockStmt);
int LLVMBlockStmt(Node* BlockStmt);

//IfStmt.c
void dealIfStmt(Node* IfStmt);
int processIfStmt(Node* IfStmt);
int LLVMIfStmt(Node* IfStmt);

//ForsStmt.c
void dealForsStmt(Node* ForsStmt);
int processForsStmt(Node* ForsStmt);
int LLVMForsStmt(Node* ForsStmt);
int getForFormat(Node* ForsStmt);

//BreakStmt.c
void dealBreakStmt(Node* BreakStmt);
int processBreakStmt(Node* BreakStmt);
int LLVMBreakStmt(Node* BreakStmt);

//ContinueStmt.c
void dealContinueStmt(Node* ContinueStmt);
int processContinueStmt(Node* ContinueStmt);
int LLVMContinueStmt(Node* ContinueStmt);

//ReturnStmt.c
void dealReturnStmt(Node* ReturnStmt);
int processReturnStmt(Node* ReturnStmt);
int LLVMReturnStmt(Node* ReturnStmt);

//PrintfStmt.c
void dealPrintfStmt(Node* PrintfStmt);
int processPrintfStmt(Node* PrintfStmt);
int LLVMPrintfStmt(Node* PrintfStmt);

//ForStmt.c
void dealForStmt(Node* ForStmt);
int processForStmt(Node* ForStmt);

//Exp.c
void dealExp(Node* Exp);
int processExp(Node* Exp, int* Mode);
int LLVMExp(Node* Exp, int* Mode);

//Cond.c
void dealCond(Node* Cond);
int processCond(Node* Cond);

//LVal.c
void dealLVal(Node* LVal);
int processLVal(Node* LVal, int* Mode);
int LLVMLVal(Node* LVal, int* Mode, int needLoad);

//PrimaryExp.c
void dealPrimaryExp(Node* PrimaryExp);
int processPrimaryExp(Node* PrimaryExp, int* Mode);
int LLVMPrimaryExp(Node* PrimaryExp, int* Mode);

//Number.c
void dealNumber(Node* Number);
int processNumber(Node* Number, int* Mode);
int LLVMNumber(Node* Number, int* Mode);

//UnaryExp.c
void dealUnaryExp(Node* UnaryExp);
int processUnaryExp(Node* UnaryExp, int* Mode);
int LLVMUnaryExp(Node* UnaryExp, int* Mode);

//UnaryOp.c
void dealUnaryOp(Node* UnaryOp);
int processUnaryOp(Node* UnaryOp);

//FuncRParams.c
void dealFuncRParams(Node* FuncRParams);
int processFuncRParams(Node* FuncRParams, int* FuncRParamsTypeVal);
int LLVMFuncRParams(Node* FuncRParams, int* Modes_0, int* Modes_1);

//MulExp.c
void dealMulExp(Node* MulExp);
int processMulExp(Node* MulExp, int* Mode);
int LLVMMulExp(Node* MulExp, int* Mode);

//AddExp.c
void dealAddExp(Node* AddExp);
int processAddExp(Node* AddExp, int* Mode);
int LLVMAddExp(Node* AddExp, int* Mode);

//RelExp.c
void dealRelExp(Node* RelExp);
int processRelExp(Node* RelExpNd);
int LLVMRelExp(Node* RelExp, int* Mode);

//EqExp.c
void dealEqExp(Node* EqExp);
int processEqExp(Node* EqExp);
int LLVMEqExp(Node* EqExp, int* Mode);

//LAndExp.c
void dealLAndExp(Node* LAndExp);
int processLAndExp(Node* LAndExp);
int LLVMLAndExp(Node* LAndExp, int* Mode, int* LabelNums);

//LOrExp.c
void dealLOrExp(Node* LOrExp);
int processLOrExp(Node* LOrExp);
int LLVMLOrExp(Node* LOrExp, int* Mode, int* LabelNums);

//ConstExp.c
void dealConstExp(Node* ConstExp);
int processConstExp(Node* ConstExp);
#endif