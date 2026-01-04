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
            if (Mode[1] != 0) { 
                if (Op == DIV) Mode[1] = value / Mode[1];
                else if (Op == MOD) Mode[1] = value % Mode[1];
            } else Mode[1] = value; // 除零会出错
        }
    } else mulExpType = processUnaryExp(MulExp->children[0], Mode);

    return mulExpType;
}

int     LLVMMulExp(Node* MulExp, int* Mode) {
    Instruction* instruction;

    if (MulExp->children[0]->type == MulExpNd) {
        int OpCode = (strcmp(MulExp->children[1]->content, "*") == 0) ? LLVM__MUL :
                     (strcmp(MulExp->children[1]->content, "/") == 0) ? LLVM__DIV : LLVM__REM;
        
        LLVMMulExp(MulExp->children[0], Mode);
        int l_source = Mode[0], l_index = Mode[1];
        if (l_source == SOURCE_CONSTNUM && l_index == 0 && OpCode == LLVM__MUL) { // 乘0优化
            Mode[0] = SOURCE_CONSTNUM; Mode[1] = 0;
            return 0; }

        LLVMUnaryExp(MulExp->children[2], Mode);
        int r_source = Mode[0], r_index = Mode[1];

        //--------------常数折叠--------------
        if (l_source == SOURCE_CONSTNUM && r_source == SOURCE_CONSTNUM) { 
            if (OpCode == LLVM__MUL) { Mode[0] = SOURCE_CONSTNUM; Mode[1] = l_index * r_index; } 
            else if (OpCode == LLVM__DIV) {
                if (l_index == -2147483648 && r_index == -1) {
                    Mode[0] = SOURCE_CONSTNUM; 
                    Mode[1] = -2147483648;
                } else { Mode[0] = SOURCE_CONSTNUM; Mode[1] = l_index / r_index; }
            }
            else { Mode[0] = SOURCE_CONSTNUM; Mode[1] = l_index % r_index; }
            return 0;
        }

        
        if (OpCode == LLVM__MUL) {
            if (r_source == SOURCE_CONSTNUM) {  // 保证常数出现在左边
            int temp = l_source; l_source = r_source; r_source = temp;
            temp = l_index; l_index = r_index; r_index = temp; }

            if (l_source == SOURCE_CONSTNUM) { // 乘优化
                if (l_index == 0) { // 乘0
                    Mode[0] = SOURCE_CONSTNUM; Mode[1] = 0; return 0;
                } else if (l_index == 1) { // 乘1
                    Mode[0] = r_source; Mode[1] = r_index; return 0;
                } else if (l_index == -1) { // 乘-1
                    // %result = sub <type> 0, %r
                    int aram_result = module->functions[funcDefIdx]->functionAramIdx++;
                    TV.type_Type[0] = LLVM__I32; TV.type_Size[0] = 1;
                    TV.value_Source[0] = SOURCE_LOCAL; TV.value_Index[0] = aram_result;
                    TV.value_Source[1] = SOURCE_CONSTNUM; TV.value_Index[1] = 0;
                    TV.value_Source[2] = r_source; TV.value_Index[2] = r_index;
                    instruction = newInstrution(LLVM__SUB, INS_FIRST_FORM, 1, 3, INS_NO_COND, INS_NO_MODIFIER, NULL);
                    addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);
                    pushStack(-2, -2, 0, aram_result, LLVM__I32, 1);
                    Mode[0] = SOURCE_LOCAL; Mode[1] = aram_result; return 0;
                } 
                 else if (l_index == 2) { // 乘2
                    // %result = add <type> %r, %r
                    int aram_result = module->functions[funcDefIdx]->functionAramIdx++;
                    TV.type_Type[0] = LLVM__I32; TV.type_Size[0] = 1;
                    TV.value_Source[0] = SOURCE_LOCAL; TV.value_Index[0] = aram_result;
                    TV.value_Source[1] = r_source; TV.value_Index[1] = r_index;
                    TV.value_Source[2] = r_source; TV.value_Index[2] = r_index;
                    instruction = newInstrution(LLVM__ADD, INS_FIRST_FORM, 1, 3, INS_NO_COND, INS_NO_MODIFIER, NULL);
                    addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);
                    pushStack(-2, -2, 0, aram_result, LLVM__I32, 1);
                    Mode[0] = SOURCE_LOCAL; Mode[1] = aram_result; return 0;
                } else if (l_index == 3) { // 乘3
                    // %result = add <type> %r, %r
                    int aram_result = module->functions[funcDefIdx]->functionAramIdx++;
                    TV.type_Type[0] = LLVM__I32; TV.type_Size[0] = 1;
                    TV.value_Source[0] = SOURCE_LOCAL; TV.value_Index[0] = aram_result;
                    TV.value_Source[1] = r_source; TV.value_Index[1] = r_index;
                    TV.value_Source[2] = r_source; TV.value_Index[2] = r_index;
                    instruction = newInstrution(LLVM__ADD, INS_FIRST_FORM, 1, 3, INS_NO_COND, INS_NO_MODIFIER, NULL);
                    addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);
                    pushStack(-2, -2, 0, aram_result, LLVM__I32, 1);

                    // %result = add <type> %reslut, %r
                    aram_result = module->functions[funcDefIdx]->functionAramIdx++;
                    TV.type_Type[0] = LLVM__I32; TV.type_Size[0] = 1;
                    TV.value_Source[0] = SOURCE_LOCAL; TV.value_Index[0] = aram_result;
                    TV.value_Source[1] = SOURCE_LOCAL; TV.value_Index[1] = aram_result - 1;
                    TV.value_Source[2] = r_source; TV.value_Index[2] = r_index;
                    instruction = newInstrution(LLVM__ADD, INS_FIRST_FORM, 1, 3, INS_NO_COND, INS_NO_MODIFIER, NULL);
                    addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);
                    pushStack(-2, -2, 0, aram_result, LLVM__I32, 1);

                    Mode[0] = SOURCE_LOCAL; Mode[1] = aram_result; return 0;
                }
            }
        } else if (OpCode == LLVM__DIV) { // 除优化
            if (r_source == SOURCE_CONSTNUM && r_index == 1) { // 除1
                Mode[0] = l_source; Mode[1] = l_index; return 0;
            } else if (r_source == SOURCE_CONSTNUM && r_index == -1) { // 除-1
                // %result = sub <type> 0, %l
                int aram_result = module->functions[funcDefIdx]->functionAramIdx++;
                TV.type_Type[0] = LLVM__I32; TV.type_Size[0] = 1;
                TV.value_Source[0] = SOURCE_LOCAL; TV.value_Index[0] = aram_result;
                TV.value_Source[1] = SOURCE_CONSTNUM; TV.value_Index[1] = 0;
                TV.value_Source[2] = l_source; TV.value_Index[2] = l_index;
                instruction = newInstrution(LLVM__SUB, INS_FIRST_FORM, 1, 3, INS_NO_COND, INS_NO_MODIFIER, NULL);
                addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);
                pushStack(-2, -2, 0, aram_result, LLVM__I32, 1);
                Mode[0] = SOURCE_LOCAL; Mode[1] = aram_result; return 0;
            } else if (r_source == l_source && r_index == l_index) { // 除自身
                Mode[0] = SOURCE_CONSTNUM; Mode[1] = 1; return 0;
            }
        } else { // OpCode == LLVM__REM
            if (r_source == SOURCE_CONSTNUM) { // 取模优化
                if (r_index == 1 || r_index == -1) { // 模+-1
                    Mode[0] = SOURCE_CONSTNUM; Mode[1] = 0; return 0;
                }
            }
        }
        
            
        //------------------------------------
        
        // %result = <mul|div|rem> <type> %l, %r
        int aram_result = module->functions[funcDefIdx]->functionAramIdx++;
        TV.type_Type[0] = LLVM__I32; TV.type_Size[0] = 1;
        TV.value_Source[0] = SOURCE_LOCAL; TV.value_Index[0] = aram_result;
        TV.value_Source[1] = l_source; TV.value_Index[1] = l_index;
        TV.value_Source[2] = r_source; TV.value_Index[2] = r_index;
        instruction = newInstrution(OpCode, INS_FIRST_FORM, 1, 3, INS_NO_COND, INS_NO_MODIFIER, NULL);
        addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);

        pushStack(-2, -2, 0, aram_result, LLVM__I32, 1);

        Mode[0] = SOURCE_LOCAL; Mode[1] = aram_result;
    } else LLVMUnaryExp(MulExp->children[0], Mode);

    return 0;
}