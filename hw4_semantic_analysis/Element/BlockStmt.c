#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//BlockStmt → Block
void dealBlockStmt(Node* BlockStmt) {
    Node* Block = initialNode(BlockNd, "<Block>", BlockStmt, "");
    dealBlock(Block);
}