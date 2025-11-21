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
    Instruction* instruction;
    int type;

    if (EqExp->children[0]->type == EqExpNd) {
        int left[2], right[2];
        type = LLVMEqExp(EqExp->children[0], Mode);
        // %l = zext i1 %eq to i32
        if (type == LLVM__I1) {
            int aram_l = module->functions[funcDefIdx]->functionAramIdx++;
            TV.type_Type[0] = LLVM__I1; TV.type_Size[0] = 1;
            TV.type_Type[1] = LLVM__I32; TV.type_Size[1] = 1;
            TV.value_Source[0] = SOURCE_LOCAL; TV.value_Index[0] = aram_l;
            TV.value_Source[1] = Mode[0]; TV.value_Index[1] = Mode[1];
            instruction = newInstrution(LLVM__ZEXT, INS_FIRST_FORM, 2, 2, INS_NO_COND, INS_NO_MODIFIER, NULL);
            addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);

            left[0] = SOURCE_LOCAL; left[1] = aram_l;
        } else { left[0] = Mode[0]; left[1] = Mode[1]; }

        type = LLVMRelExp(EqExp->children[2], Mode);
        // %r = zext i1 %rel to I32
        if (type == LLVM__I1) {
            int aram_r = module->functions[funcDefIdx]->functionAramIdx++;
            TV.type_Type[0] = LLVM__I1; TV.type_Size[0] = 1;
            TV.type_Type[1] = LLVM__I32; TV.type_Size[1] = 1;
            TV.value_Source[0] = SOURCE_LOCAL; TV.value_Index[0] = aram_r;
            TV.value_Source[1] = Mode[0]; TV.value_Index[1] = Mode[1];
            instruction = newInstrution(LLVM__ZEXT, INS_FIRST_FORM, 2, 2, INS_NO_COND, INS_NO_MODIFIER, NULL);
            addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);

            right[0] = SOURCE_LOCAL; right[1] = aram_r;
        } else { right[0] = Mode[0]; right[1] = Mode[1]; }

        // %result = icmp (eq|ne) i32 %l %r
        int aram_result = module->functions[funcDefIdx]->functionAramIdx++;
        TV.type_Type[0] = LLVM__I32; TV.type_Size[0] = 1;
        TV.value_Source[0] = SOURCE_LOCAL; TV.value_Index[0] = aram_result;
        TV.value_Source[1] = left[0]; TV.value_Index[1] = left[1];
        TV.value_Source[2] = right[0]; TV.value_Index[2] = right[1];
        int cond = (strcmp(EqExp->children[1]->content, "==") == 0) ? LLVM__EQ : LLVM__NE;
        instruction = newInstrution(LLVM__ICMP, INS_FIRST_FORM, 1, 3, cond, INS_NO_MODIFIER, NULL);
        addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);

        Mode[0] = SOURCE_LOCAL; Mode[1] = aram_result;
        return LLVM__I1;
    } else {
        type = LLVMRelExp(EqExp->children[0], Mode);
        return type;
    }
    
    return 0;
}