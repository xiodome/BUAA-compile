#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//CompUnit → {Decl} {FuncDef} MainFuncDef
void dealCompUnit(Node* CompUnit) {
    while (isDecl()) {
        Node* Decl = initialNode(DeclNd, "<Decl>", CompUnit, "");
        dealDecl(Decl);
    }
    while (isFuncDef()) {
        Node* FuncDef = initialNode(FuncDefNd, "<FuncDef>", CompUnit, "");
        dealFuncDef(FuncDef);
    }
    if (isMainFuncDef()) {
        Node* MainFuncDef = initialNode(MainFuncDefNd, "<MainFuncDef>", CompUnit, "");
        dealMainFuncDef(MainFuncDef);
        if (idx != tokenCount) parserError("unexpected tokens after main function");
    } else {
        parserError("expected main function");
    }
}

int processCompUnit(Node* CompUnit) {
    int i = 0;
    while (CompUnit->children[i]->type == DeclNd) {
        processDecl(CompUnit->children[i++]); 
    }
    while (CompUnit->children[i]->type == FuncDefNd) {
        processFuncDef(CompUnit->children[i++]);
    }
    processMainFuncDef(CompUnit->children[i++]);
    
    return 0;
}

int LLVMCompUnit(Node* CompUnit) {  // 倒序处理，方便删除无用函数
    funcDefIdx = symbolTable->functionDefSize - 1; //反向处理，从main开始
    module->functions[funcDefIdx]->isCalled = 1; // main 函数肯定被调用过
    int i = CompUnit->childCount - 1;
    LLVMMainFuncDef(CompUnit->children[i--]);
    funcDefIdx--;
    
    for (; i >= 0 && CompUnit->children[i]->type == FuncDefNd; i--) {
        LLVMFuncDef(CompUnit->children[i]);
        funcDefIdx--;
    }
    
    return 0;
}