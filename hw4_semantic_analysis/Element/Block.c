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

int processBlock(Node* Block, bool needUpdateDepth) {
    int i = 0;
    processToken(Block->children[i++], "LBRACE");

    if (needUpdateDepth) {
        symbolTable->funcSymMap[symbolTable->functionDefSize - 1]->mapSize++;
        symbolTable->funcSymMap[symbolTable->functionDefSize - 1]->nowDepth++;
    }

    while (Block->children[i]->type == BlockItemNd) {
        processBlockItem(Block->children[i++]);   
    }
    processToken(Block->children[i++], "RBRACE");

    symbolTable->funcSymMap[symbolTable->functionDefSize - 1]->nowDepth--;

    return 0;
}