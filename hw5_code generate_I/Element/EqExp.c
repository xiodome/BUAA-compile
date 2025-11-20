#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//EqExp → RelExp | EqExp ('==' | '!=') RelExp
//EqExp → RelExp { ('==' | '!=') RelExp }
void dealEqExp(Node* EqExp) {
    Node* nodes[256] = { NULL };
    int nodeSum = 0; 

    nodes[nodeSum] = initialNode(RelExpNd, "<RelExp>", NULL, "");
    dealRelExp(nodes[nodeSum++]);

    while (isEqOp()) { //loop till no ('==' | '!=')
        nodes[nodeSum++] =  dealToken(NULL, tokens[idx].tkCodeVal, tokens[idx].tkName);

        nodes[nodeSum] = initialNode(RelExpNd, "<RelExp>", NULL, "");
        dealRelExp(nodes[nodeSum++]);
    }

    eliminateTree(EqExp, nodes, nodeSum);
}

int processEqExp(Node* EqExp) {
    int i = 0;
    char TkCode[20];

    if (EqExp->children[0]->type == EqExpNd) {
        processEqExp(EqExp->children[i++]);
        if (i >= EqExp->childCount) return 0;
        if (strcmp(EqExp->children[i]->content, "==") == 0) strcpy(TkCode, "EQL");
        else strcpy(TkCode, "NEQ");
        processToken(EqExp->children[i++], TkCode);
        if (i >= EqExp->childCount) return 0;
        processRelExp(EqExp->children[i++]);
    } else processRelExp(EqExp->children[0]);

    return 0;
}

int LLVMEqExp(Node* EqExp, int* Mode) {
    Mode[0] = SOURCE_LOCAL;
    Mode[1] = module->functions[funcDefIdx]->functionAramIdx++;

    TV.value_Source[0] = Mode[0]; TV.value_Index[0] = Mode[1];
    Instruction* ins = newInstrution(LLVM__EQEXP, INS_FIRST_FORM, 0, 1, INS_NO_COND, INS_NO_MODIFIER, NULL);
    addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], ins);
    return 0;
}