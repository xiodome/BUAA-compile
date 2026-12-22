#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//Block → '{' { BlockItem } '}'
void dealBlock(Node* Block) {
    dealToken(Block, LBRACE, "{");
    while (tokens[idx].tkCodeVal != RBRACE) { //loop till }
        if (idx >= tokenCount) parserError("expected closing brace");
        int previous = idx;
        Node* BlockItem = initialNode(BlockItemNd, "<BlockItem>", Block, "");
        dealBlockItem(BlockItem);
        if (idx == previous) parserError("unable to parse block item");
    }

    dealToken(Block, RBRACE, "}");
}

int processBlock(Node* Block, bool needUpdateDepth) {
    int i = 0;
    int lastDepth = symbolTable->funcSymMap[symbolTable->functionDefSize - 1]->nowDepth;
    processToken(Block->children[i++], "LBRACE");
    if (needUpdateDepth) {
        symbolTable->funcSymMap[symbolTable->functionDefSize - 1]->mapSize++;
        undateMapSize();
        symbolTable->funcSymMap[symbolTable->functionDefSize - 1]->nowDepth = symbolTable->funcSymMap[symbolTable->functionDefSize - 1]->mapSize - 1;
    }

    while (Block->children[i]->type == BlockItemNd) {
        processBlockItem(Block->children[i++]);  
    }
    
    processToken(Block->children[i++], "RBRACE");
    
    symbolTable->funcSymMap[symbolTable->functionDefSize - 1]->nowDepth = lastDepth;
    
    return 0;
}

int LLVMBlock(Node* Block, FuncInside** FParamsInside) {
    int now = module->functions[funcDefIdx]->insidesSize - 1;
    module->functions[funcDefIdx]->functionLevelQueue[0][module->functions[funcDefIdx]->functionLevelQueueEnd] = now;
    module->functions[funcDefIdx]->functionLevelQueue[1][module->functions[funcDefIdx]->functionLevelQueueEnd++] = STACK_LEVEL_IN;
    
    // 先搞形参
    if (FParamsInside != NULL) {
        for (int i = 0; i < symbolTable->functionDefs[funcDefIdx]->funcFParamsCount; i++) {
            addOKFuncInside(FParamsInside[i]);
        }
    }
    for (int i = 1; Block->children[i]->type == BlockItemNd; i++) LLVMBlockItem(Block->children[i]);
        
    now = module->functions[funcDefIdx]->insidesSize - 1;
    module->functions[funcDefIdx]->functionLevelQueue[0][module->functions[funcDefIdx]->functionLevelQueueEnd] = now;
    module->functions[funcDefIdx]->functionLevelQueue[1][module->functions[funcDefIdx]->functionLevelQueueEnd++] = STACK_LEVEL_OUT;
        
    return 0;
}