#ifndef ELEMENT_H
#define ELEMENT_H

//Token.c
Node* dealToken(Node* father, int TkCode, char* content);

//CompUnit.c
void dealCompUnit(Node* CompUnit);

//Decl.c
void dealDecl(Node* Decl);

//ConstDecl.c
void dealConstDecl(Node* ConstDecl);

//Btype.c
void dealBType(Node* Btype);

//ConstDef.c
void dealConstDef(Node* ConstDef);

//ConstInitVal.c
void dealConstInitVal(Node* ConstInitVal);

//VarDecl.c
void dealVarDecl(Node* VarDecl);

//VarDef.c
void dealVarDef(Node* VarDef);

//InitVal.c
void dealInitVal(Node* InitVal);

//FuncDef.c
void dealFuncDef(Node* FuncDef);

//MainFuncDef.c
void dealMainFuncDef(Node* MainFuncDef);

//FuncType.c
void dealFuncType(Node* FuncType);

//FuncFParams.c
void dealFuncFParams(Node* FuncFParams);

//FuncFParam.c
void dealFuncFParam(Node* FuncFParam);

//Block.c
void dealBlock(Node* Block);

//BlockItem.c
void dealBlockItem(Node* BlockItem);

//Stmt.c
void dealStmt(Node* Stmt);

//LValStmt.c
void dealLValStmt(Node* LValStmt);

//EmptyStmt.c
void dealEmptyStmt(Node* EmptyStmt);

//BlockStmt.c
void dealBlockStmt(Node* BlockStmt);

//IfStmt.c
void dealIfStmt(Node* IfStmt);

//ForsStmt.c
void dealForsStmt(Node* ForsStmt);

//BreakStmt.c
void dealBreakStmt(Node* BreakStmt);

//ContinueStmt.c
void dealContinueStmt(Node* ContinueStmt);

//ReturnStmt.c
void dealReturnStmt(Node* ReturnStmt);

//PrintfStmt.c
void dealPrintfStmt(Node* PrintfStmt);

//ForStmt.c
void dealForStmt(Node* ForStmt);

//Exp.c
void dealExp(Node* Exp);

//Cond.c
void dealCond(Node* Cond);

//LVal.c
void dealLVal(Node* LVal);

//PrimaryExp.c
void dealPrimaryExp(Node* PrimaryExp);

//Number.c
void dealNumber(Node* Number);

//UnaryExp.c
void dealUnaryExp(Node* UnaryExp);

//UnaryOp.c
void dealUnaryOp(Node* UnaryOp);

//FuncRParams.c
void dealFuncRParams(Node* FuncRParams);

//MulExp.c
void dealMulExp(Node* MulExp);

//AddExp.c
void dealAddExp(Node* AddExp);

//RelExp.c
void dealRelExp(Node* RelExp);

//EqExp.c
void dealEqExp(Node* EqExp);

//LAndExp.c
void dealLAndExp(Node* LAndExp);

//LOrExp.c
void dealLOrExp(Node* LOrExp);

//ConstExp.c
void dealConstExp(Node* ConstExp);
#endif