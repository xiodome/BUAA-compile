#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//Decl → ConstDecl | VarDecl
void dealDecl(Node* Decl) {
    if (isConstDecl()) {
        Node* ConstDecl = initialNode(ConstDeclNd, "<ConstDecl>", Decl, "");
        dealConstDecl(ConstDecl);
    } else if (isVarDecl()) {
        Node* VarDecl = initialNode(VarDeclNd, "<VarDecl>", Decl, "");
        dealVarDecl(VarDecl);
    } else {
        printf("unknown Decl type! idx:%d\n", idx);
    }
}

int processDecl(Node* Decl) {
    if (Decl->children[0]->type == ConstDeclNd) processConstDecl(Decl->children[0]);
    else processVarDecl(Decl->children[0]);
    
    return 0;
}

int LLVMDecl(Node* Decl) {
    if (Decl->children[0]->type == ConstDeclNd) LLVMConstDecl(Decl->children[0]);
    else LLVMVarDecl(Decl->children[0]);   
    return 0;
}