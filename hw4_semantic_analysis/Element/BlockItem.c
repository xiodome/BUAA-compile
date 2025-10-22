#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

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