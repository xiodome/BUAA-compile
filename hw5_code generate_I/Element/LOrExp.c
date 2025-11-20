#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//LOrExp → LAndExp | LOrExp '||' LAndExp // a
//LOrExp → LAndExp { '||' LAndExp }
void dealLOrExp(Node* LOrExp) {
    Node* nodes[256] = { NULL };
    int nodeSum = 0;

    nodes[nodeSum] = initialNode(LAndExpNd, "<LAndExp>", NULL, "");
    dealLAndExp(nodes[nodeSum++]);

    while (tokens[idx].tkCodeVal == OR) { //loop till no ||
        nodes[nodeSum++] = dealToken(NULL, OR, "||");

        nodes[nodeSum] = initialNode(LAndExpNd, "<LAndExp>", NULL, "");
        dealLAndExp(nodes[nodeSum++]);
    }

    eliminateTree(LOrExp, nodes, nodeSum);
}

int processLOrExp(Node* LOrExp) {
    int i = 0;

    if (LOrExp->children[0]->type == LOrExpNd) {
        processLOrExp(LOrExp->children[i++]);
        processToken(LOrExp->children[i++], "OR");
        processLAndExp(LOrExp->children[i++]);
    } else processLAndExp(LOrExp->children[0]);

    return 0;
}

int LLVMLOrExp(Node* LOrExp, int* Mode, int* LabelNums) {
    /*if (LabelNums[0] == -1 && LabelNums[1] == -1) {
        if (LOrExp->children[0]->type == LOrExpNd) {
            LLVMLOrExp(LOrExp->children[0], Mode, LabelNums);
            LLVMLAndExp(LOrExp->children[2], Mode, LabelNums);}
        else LLVMLAndExp(LOrExp->children[0], Mode, LabelNums);
        return 0;}*/

    Instruction* instruction;
    if (LOrExp->children[0]->type == LOrExpNd) {
        int new_iffalse_label = module->functions[funcDefIdx]->functionAramIdx++;

        if (LabelNums[0] == -1 && LabelNums[1] == -1) {
            LabelNums[0] = 114514; LabelNums[1] = 114514;}

        int newLabelNums[2] = {LabelNums[0], new_iffalse_label};
        LLVMLOrExp(LOrExp->children[0], Mode, newLabelNums);
        
        // <label>:
        TV.value_Source[0] = SOURCE_LOCAL; TV.value_Index[0] = new_iffalse_label;
        instruction = newInstrution(LLVM__LABEL, INS_FIRST_FORM, 0, 1, INS_NO_COND, INS_NO_MODIFIER, NULL);
        addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);

        LLVMLAndExp(LOrExp->children[2], Mode, LabelNums);
    } else {
        if (LabelNums[0] == -1 && LabelNums[1] == -1) {
            LabelNums[0] = 114514; LabelNums[1] = 114514;}
        LLVMLAndExp(LOrExp->children[0], Mode, LabelNums);
    }
    return 0;
}