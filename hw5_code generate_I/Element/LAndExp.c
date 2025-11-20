#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//LAndExp → EqExp | LAndExp '&&' EqExp // a
//LAndExp → EqExp { '&&' EqExp }
void dealLAndExp(Node* LAndExp) {
    Node* nodes[256] = { NULL };
    int nodeSum = 0; 

    nodes[nodeSum] = initialNode(EqExpNd, "<EqExp>", NULL, "");
    dealEqExp(nodes[nodeSum++]);

    while (tokens[idx].tkCodeVal == AND) { //loop till no &&
        nodes[nodeSum++] = dealToken(NULL, AND, "&&");

        nodes[nodeSum] = initialNode(EqExpNd, "<EqExp>", NULL, "");
        dealEqExp(nodes[nodeSum++]);
    }

    eliminateTree(LAndExp, nodes, nodeSum);
}

int processLAndExp(Node* LAndExp) {
    int i = 0;

    if (LAndExp->children[0]->type == LAndExpNd) {
        processLAndExp(LAndExp->children[i++]);
        processToken(LAndExp->children[i++], "AND");
        processEqExp(LAndExp->children[i++]);
    } else processEqExp(LAndExp->children[0]);

    return 0;
}

int LLVMLAndExp(Node* LAndExp, int* Mode, int* LabelNums) {
    /*
    if (LabelNums[0] == -1 && LabelNums[1] == -1) {
        if (LAndExp->children[0]->type == LAndExpNd) {
            LLVMLAndExp(LAndExp->children[0], Mode, LabelNums);
           LLVMEqExp(LAndExp->children[2], Mode);}
        else LLVMEqExp(LAndExp->children[0], Mode);
        return 0;}*/

    Instruction* instruction;
    if (LAndExp->children[0]->type == LAndExpNd) {
        int new_iftrue_label = module->functions[funcDefIdx]->functionAramIdx++;
        int newLabelNums[2] = {new_iftrue_label, LabelNums[1]};
        LLVMLAndExp(LAndExp->children[0], Mode, newLabelNums);
        
        // <label>:
        TV.value_Source[0] = SOURCE_LOCAL; TV.value_Index[0] = new_iftrue_label;
        instruction = newInstrution(LLVM__LABEL, INS_FIRST_FORM, 0, 1, INS_NO_COND, INS_NO_MODIFIER, NULL);
        addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);

        LLVMEqExp(LAndExp->children[2], Mode);

        // br i1 <cond>, label <iftrue>, label <iffalse>
        TV.value_Source[0] = Mode[0]; TV.value_Index[0] = Mode[1];
        TV.value_Source[1] = TV.value_Source[2] = SOURCE_LOCAL;
        TV.value_Index[1] = LabelNums[0]; TV.value_Index[2] = LabelNums[1];
        instruction = newInstrution(LLVM__BR, INS_FIRST_FORM, 0, 3, INS_NO_COND, INS_NO_MODIFIER, NULL);
        addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);
    } else {
        LLVMEqExp(LAndExp->children[0], Mode);

        // br i1 <cond>, label <iftrue>, label <iffalse>
        TV.value_Source[0] = Mode[0]; TV.value_Index[0] = Mode[1];
        TV.value_Source[1] = TV.value_Source[2] = SOURCE_LOCAL;
        TV.value_Index[1] = LabelNums[0]; TV.value_Index[2] = LabelNums[1];
        instruction = newInstrution(LLVM__BR, INS_FIRST_FORM, 0, 3, INS_NO_COND, INS_NO_MODIFIER, NULL);
        addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);    
    }
    return 0;
}