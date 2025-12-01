#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

int j = 0;
//BlockItem → Decl | Stmt
void dealBlockItem(Node* BlockItem) {
    if (isDecl()) {
        Node* Decl = initialNode(DeclNd, "<Decl>", BlockItem, "");
        dealDecl(Decl);
    } else if (isStmt()) {
        Node* Stmt = initialNode(StmtNd, "<Stmt>", BlockItem, "");
        dealStmt(Stmt);
    } else {
        printf("unknown BlockItem type! idx:%d\n", idx);
    }
}

int processBlockItem(Node* BlockItem) {
    if (BlockItem->children[0]->type == DeclNd) processDecl(BlockItem->children[0]);
    else processStmt(BlockItem->children[0]);
    return 0;
}

int LLVMBlockItem(Node* BlockItem) {
    if (BlockItem->children[0]->type == DeclNd) LLVMDecl(BlockItem->children[0]);
    else LLVMStmt(BlockItem->children[0]);
    return 0;
}