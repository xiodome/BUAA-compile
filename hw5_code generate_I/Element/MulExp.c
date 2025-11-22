#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//MulExp → UnaryExp | MulExp ('*' | '/' | '%') UnaryExp
//MulExp → UnaryExp { ('*' | '/' | '%') UnaryExp }
void dealMulExp(Node* MulExp) {
    Node* nodes[256] = { NULL };
    int nodeSum = 0;  

    nodes[nodeSum] = initialNode(UnaryExpNd, "<UnaryExp>", NULL, "");
    dealUnaryExp(nodes[nodeSum++]);

    while (isMulOp()) { //loop till no ('*' | '/' | '%')
        nodes[nodeSum++] =  dealToken(NULL, tokens[idx].tkCodeVal, tokens[idx].tkName);

        nodes[nodeSum] = initialNode(UnaryExpNd, "<UnaryExp>", NULL, "");
        dealUnaryExp(nodes[nodeSum++]);
    }

    eliminateTree(MulExp, nodes, nodeSum);
}

int processMulExp(Node* MulExp, int* Mode) { //返回类型
    int i = 0;
    char TkCode[20];
    int mulExpType = EMPTY;
    int Op, value;

    if (MulExp->children[0]->type == MulExpNd) {
        mulExpType = processMulExp(MulExp->children[i++], Mode);
        if (Mode[0] == CONSTEXP) value = Mode[1];
        if (strcmp(MulExp->children[i]->content, "*") == 0) {
            strcpy(TkCode, "MULT");
            Op = MULT;
        } else if (strcmp(MulExp->children[i]->content, "/") == 0) {
            strcpy(TkCode, "DIV");
            Op = DIV;
        } else {
            strcpy(TkCode, "MOD");
            Op = MOD;
        }
        processToken(MulExp->children[i++], TkCode);
        if (processUnaryExp(MulExp->children[i++], Mode) != mulExpType) mulExpType = EMPTY; //保证类型相同

        if (Mode[0] == CONSTEXP) {  // 要求值
            if (Op == MULT) Mode[1] = value * Mode[1];
            else if (Op == DIV) Mode[1] = value / Mode[1];
            else Mode[1] = value % Mode[1];
        }
    } else mulExpType = processUnaryExp(MulExp->children[0], Mode);

    return mulExpType;
}

int LLVMMulExp(Node* MulExp, int* Mode) {
    Instruction* instruction;

    if (MulExp->children[0]->type == MulExpNd) {
        LLVMMulExp(MulExp->children[0], Mode);
        int l_source = Mode[0], l_index = Mode[1];

        LLVMUnaryExp(MulExp->children[2], Mode);
        int r_source = Mode[0], r_index = Mode[1];
        
        // %result = <mul|div|rem> <type> %l, %r
        int aram_result = module->functions[funcDefIdx]->functionAramIdx++;
        TV.type_Type[0] = LLVM__I32; TV.type_Size[0] = 1;
        TV.value_Source[0] = SOURCE_LOCAL; TV.value_Index[0] = aram_result;
        TV.value_Source[1] = l_source; TV.value_Index[1] = l_index;
        TV.value_Source[2] = r_source; TV.value_Index[2] = r_index;
        int OpCode = (strcmp(MulExp->children[1]->content, "*") == 0) ? LLVM__MUL :
                     (strcmp(MulExp->children[1]->content, "/") == 0) ? LLVM__DIV : LLVM__REM;
        instruction = newInstrution(OpCode, INS_FIRST_FORM, 1, 3, INS_NO_COND, INS_NO_MODIFIER, NULL);
        addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);

        pushStack(-2, -2, 0, aram_result, LLVM__I32, 1);

        Mode[0] = SOURCE_LOCAL; Mode[1] = aram_result;
    } else LLVMUnaryExp(MulExp->children[0], Mode);

    return 0;
}