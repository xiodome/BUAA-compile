#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//FuncRParams → Exp { ',' Exp }
void dealFuncRParams(Node* FuncRParams) {
    Node* Exp = initialNode(ExpNd, "<Exp>", FuncRParams, "");
    dealExp(Exp);

    while (tokens[idx].tkCodeVal == COMMA) {//loop till no ,
        dealToken(FuncRParams, COMMA, ",");

        Node* Exp = initialNode(ExpNd, "<Exp>", FuncRParams, "");
        dealExp(Exp);
    }
}

int processFuncRParams(Node* FuncRParams, int* FuncRParamsTypeVal) {
    int i = 0;
    int funcRParamsCount = 0;
    int Mode[2] = {NORMALEXP, 0};

    FuncRParamsTypeVal[funcRParamsCount++] = processExp(FuncRParams->children[i++], Mode);
    while (i != FuncRParams->childCount && strcmp(FuncRParams->children[i]->content, ",") == 0) {
        processToken(FuncRParams->children[i++], "COMMA");
        FuncRParamsTypeVal[funcRParamsCount++] = processExp(FuncRParams->children[i++], Mode);
    }

    return funcRParamsCount;
}

int LLVMFuncRParams(Node* FuncRParams, int* Modes_0, int* Modes_1) {
    int mode[2];
    for (int i = 0; i < FuncRParams->childCount; i+=2) {
        LLVMExp(FuncRParams->children[i], mode);
        Modes_0[i / 2] = mode[0];
        Modes_1[i / 2] = mode[1];
        int T[2], V[2] = {mode[0], mode[1]};
        findTTandTSbyVSandVI(T, V);

        if (T[0] == LLVM__I32_ARRAY) {  // 实参是数组，要转换成指针
            // %r = getelementptr inbounds [size x i32], [size x i32]* %v, i32 0, i32 0
            int aram_r = module->functions[funcDefIdx]->functionAramIdx++;
            TV.type_Type[0] = TV.type_Type[1] = T[0]; 
            TV.type_Size[0] = TV.type_Size[1] = T[1];
            TV.type_Type[2] = TV.type_Type[3] = LLVM__I32;
            TV.type_Size[2] = TV.type_Size[3] = 1;
            TV.value_Source[0] = SOURCE_LOCAL; TV.value_Index[0] = aram_r;
            TV.value_Source[1] = V[0]; TV.value_Index[1] = V[1];
            TV.value_Source[2] = TV.value_Source[3] = SOURCE_CONSTNUM; 
            TV.value_Index[2] = TV.value_Index[3] = 0;
            Instruction* instruction = newInstrution(LLVM__GETELEMENTPTR, INS_FIRST_FORM, 4, 4, INS_NO_COND, LLVM__inbounds, NULL);
            addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);
            
            Modes_0[i / 2] = SOURCE_LOCAL; Modes_1[i / 2] = aram_r;

            pushStack(-2, -2, 0, aram_r, LLVM__I32_PTR, 1);
        }
    }
    return 0;
}