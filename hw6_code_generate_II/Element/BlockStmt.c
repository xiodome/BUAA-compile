#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//BlockStmt → Block
void dealBlockStmt(Node* BlockStmt) {
    Node* Block = initialNode(BlockNd, "<Block>", BlockStmt, "");
    dealBlock(Block);
}

int processBlockStmt(Node* BlockStmt) {
    processBlock(BlockStmt->children[0], true);

    return 0;
}

int LLVMBlockStmt(Node* BlockStmt) {
    LLVMBlock(BlockStmt->children[0], NULL);
    return 0;
}