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
    } else {
        printf("no MainFuncDef!\n");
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