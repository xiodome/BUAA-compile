#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//AddExp → MulExp | AddExp ('+' | '−') MulExp
//AddExp → MulExp { ('+' | '−') MulExp }
void dealAddExp(Node* AddExp) {
    Node* nodes[256] = { NULL };
    int nodeSum = 0; 

    nodes[nodeSum] = initialNode(MulExpNd, "<MulExp>", NULL, "");
    dealMulExp(nodes[nodeSum++]);

    while (isAddOp()) { //loop till no ('+' | '−')
        nodes[nodeSum++] = dealToken(NULL, tokens[idx].tkCodeVal, tokens[idx].tkName);

        nodes[nodeSum] = initialNode(MulExpNd, "<MulExp>", NULL, "");
        dealMulExp(nodes[nodeSum++]);
    }

    eliminateTree(AddExp, nodes, nodeSum);
}

int processAddExp(Node* AddExp, int* Mode) {
    int i = 0;
    char TkCode[20];
    int addExpType = EMPTY;
    int Op, value;

    if (AddExp->children[0]->type == AddExpNd) {
        addExpType = processAddExp(AddExp->children[i++], Mode);
        if (Mode[0] == CONSTEXP) value = Mode[1];
        if (strcmp(AddExp->children[i]->content, "+") == 0) {
            strcpy(TkCode, "PLUS");
            Op = PLUS;
        } else {
            strcpy(TkCode, "MINU");
            Op = MINU;
        }
        processToken(AddExp->children[i++], TkCode);
        if (processMulExp(AddExp->children[i++], Mode) != addExpType) {
            addExpType = EMPTY;
        }
        if (Mode[0] == CONSTEXP) {
            if (Op == PLUS) Mode[1] = value + Mode[1];
            else Mode[1] = value - Mode[1];
        }
    } else addExpType = processMulExp(AddExp->children[0], Mode);

    return addExpType;
}


int LLVMAddExp(Node* AddExp, int* Mode) {
    Instruction* instruction;
    
    if (AddExp->children[0]->type == AddExpNd) {
        int OpCode = (strcmp(AddExp->children[1]->content, "+") == 0) ? LLVM__ADD : LLVM__SUB;

        LLVMAddExp(AddExp->children[0], Mode);
        int l_source = Mode[0], l_index = Mode[1];

        LLVMMulExp(AddExp->children[2], Mode);
        int r_source = Mode[0], r_index = Mode[1];
       
        //--------------常数折叠--------------
        if (l_source == SOURCE_CONSTNUM && r_source == SOURCE_CONSTNUM) { 
            if (OpCode == LLVM__ADD) { Mode[0] = SOURCE_CONSTNUM; Mode[1] = l_index + r_index; } 
            else { Mode[0] = SOURCE_CONSTNUM; Mode[1] = l_index - r_index; }
            return 0;
        }  
        
        if (OpCode == LLVM__ADD) {
            if (r_source == SOURCE_CONSTNUM) {  // 保证常数出现在左边
                int temp = l_source; l_source = r_source; r_source = temp;
                temp = l_index; l_index = r_index; r_index = temp; }

            if (l_source == SOURCE_CONSTNUM) { // 加优化
                if (l_index == 0) { // 加0
                    Mode[0] = r_source; Mode[1] = r_index; return 0;
                }
            }
        } else { // OpCode == LLVM__SUB
            if (r_source == SOURCE_CONSTNUM) { // 减优化
                if (r_index == 0) { // 减0
                    Mode[0] = l_source; Mode[1] = l_index; return 0;
                }
            } else if (l_source == r_source && l_index == r_index) { // 减自身
                Mode[0] = SOURCE_CONSTNUM; Mode[1] = 0; return 0;
            }
        }
        //------------------------------------

        // %result = <add|sub> <type> %l, %r
        int aram_result = module->functions[funcDefIdx]->functionAramIdx++;
        TV.type_Type[0] = LLVM__I32; TV.type_Size[0] = 1;
        TV.value_Source[0] = SOURCE_LOCAL; TV.value_Index[0] = aram_result;
        TV.value_Source[1] = l_source; TV.value_Index[1] = l_index;
        TV.value_Source[2] = r_source; TV.value_Index[2] = r_index;
        instruction = newInstrution(OpCode, INS_FIRST_FORM, 1, 3, INS_NO_COND, INS_NO_MODIFIER, NULL);
        addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);

        pushStack(-2, -2, 0, aram_result, LLVM__I32, 1);

        Mode[0] = SOURCE_LOCAL; Mode[1] = aram_result;
    } else LLVMMulExp(AddExp->children[0], Mode);

    return 0;
}