#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//Block → '{' { BlockItem } '}'
void dealBlock(Node* Block) {
    dealToken(Block, LBRACE, "{");
    while (tokens[idx].tkCodeVal != RBRACE) { //loop till }
        Node* BlockItem = initialNode(BlockItemNd, "<BlockItem>", Block, "");
        dealBlockItem(BlockItem);
    }

    dealToken(Block, RBRACE, "}");
}