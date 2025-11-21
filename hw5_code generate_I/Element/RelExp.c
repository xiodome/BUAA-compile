#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//RelExp → AddExp | RelExp ('<' | '>' | '<=' | '>=') AddExp
//RelExp → AddExp { ('<' | '>' | '<=' | '>=') AddExp }
void dealRelExp(Node* RelExp) {
    Node* nodes[256] = { NULL };
    int nodeSum = 0; 

    nodes[nodeSum] = initialNode(AddExpNd, "<AddExp>", NULL, "");
    dealAddExp(nodes[nodeSum++]);

    while (isRelOp()) { //loop till no ('<' | '>' | '<=' | '>=')
        nodes[nodeSum++] =  dealToken(NULL, tokens[idx].tkCodeVal, tokens[idx].tkName);

        nodes[nodeSum] = initialNode(AddExpNd, "<AddExp>", NULL, "");
        dealAddExp(nodes[nodeSum++]);
    }

    eliminateTree(RelExp, nodes, nodeSum);
}

int processRelExp(Node* RelExp) {
    int i = 0;
    char TkCode[20];
    int Mode[2] = {NORMALEXP, 0};

    if (RelExp->children[0]->type == RelExpNd) {
        processRelExp(RelExp->children[i++]);
        if (strcmp(RelExp->children[i]->content, ">") == 0) strcpy(TkCode, "GRE");
        else if (strcmp(RelExp->children[i]->content, "<") == 0) strcpy(TkCode, "LSS");
        else if (strcmp(RelExp->children[i]->content, "<=") == 0) strcpy(TkCode, "LEQ");
        else strcpy(TkCode, "GEQ");
        processToken(RelExp->children[i++], TkCode);
        processAddExp(RelExp->children[i++], Mode);
    } else processAddExp(RelExp->children[0], Mode);

    return 0;
}


int LLVMRelExp(Node* RelExp, int* Mode) {
    Instruction* instruction;
    int type;

    if (RelExp->children[0]->type == RelExpNd) {
        int left[2];
        type = LLVMRelExp(RelExp->children[0], Mode);
        // %l = zext i1 %rel to i32
        if (type == LLVM__I1) {
            int aram_l = module->functions[funcDefIdx]->functionAramIdx++;
            TV.type_Type[0] = LLVM__I1; TV.type_Size[0] = 1;
            TV.type_Type[1] = LLVM__I32; TV.type_Size[1] = 1;
            TV.value_Source[0] = SOURCE_LOCAL; TV.value_Index[0] = aram_l;
            TV.value_Source[1] = Mode[0]; TV.value_Index[1] = Mode[1];
            instruction = newInstrution(LLVM__ZEXT, INS_FIRST_FORM, 2, 2, INS_NO_COND, INS_NO_MODIFIER, NULL);
            addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);

            left[0] = SOURCE_LOCAL; left[1] = aram_l;
        } else {left[0] = Mode[0]; left[1] = Mode[1]; }
        
        LLVMAddExp(RelExp->children[2], Mode);
        // 这个本来就是 i32 的了

        // %result = icmp (eq|ne) i32 %l %r
        int aram_result = module->functions[funcDefIdx]->functionAramIdx++;
        TV.type_Type[0] = LLVM__I32; TV.type_Size[0] = 1;
        TV.value_Source[0] = SOURCE_LOCAL; TV.value_Index[0] = aram_result;
        TV.value_Source[1] = left[0]; TV.value_Index[1] = left[1];
        TV.value_Source[2] = Mode[0]; TV.value_Index[2] = Mode[1];
        int cond = (strcmp(RelExp->children[1]->content, ">") == 0) ? LLVM__SGT : 
                   (strcmp(RelExp->children[1]->content, ">=") == 0) ? LLVM__SGE :
                   (strcmp(RelExp->children[1]->content, "<") == 0) ? LLVM__SLT : LLVM__SLE;
        instruction = newInstrution(LLVM__ICMP, INS_FIRST_FORM, 1, 3, cond, INS_NO_MODIFIER, NULL);
        addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);

        Mode[0] = SOURCE_LOCAL; Mode[1] = aram_result;

        return LLVM__I1;
    } else {
        LLVMAddExp(RelExp->children[0], Mode);
        return LLVM__I32;
    }

    return 0;
}