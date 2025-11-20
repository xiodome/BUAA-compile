#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//Exp → AddExp
void dealExp(Node* Exp) {
    Node* AddExp = initialNode(AddExpNd, "<AddExp>", Exp, "");
    dealAddExp(AddExp);
}

int processExp(Node* Exp, int* Mode) {
    return processAddExp(Exp->children[0], Mode);
}

int LLVMExp(Node* Exp, int* Mode) {
    Mode[0] = SOURCE_LOCAL;
    Mode[1] = module->functions[funcDefIdx]->functionAramIdx++;

    TV.value_Source[0] = Mode[0]; TV.value_Index[0] = Mode[1];
    Instruction* ins = newInstrution(LLVM__EXP, INS_FIRST_FORM, 0, 1, INS_NO_COND, INS_NO_MODIFIER, NULL);
    addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], ins);

    return 0;
}