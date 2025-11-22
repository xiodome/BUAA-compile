#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//LVal → Ident ['[' Exp ']'] // c, k
void dealLVal(Node* LVal) {
    dealToken(LVal, IDENFR, tokens[idx].tkName);

    if (tokens[idx].tkCodeVal == LBRACK) {
        dealToken(LVal, LBRACK, "[");

        Node* Exp = initialNode(ExpNd, "<Exp>", LVal, "");
        dealExp(Exp);

        //error k
        if (tokens[idx].tkCodeVal != RBRACK) {
            LVal->ndError = true;
            isError = true;
            setErrors(tokens[idx - 1].tkLine, 'k');
            return;
        }
        dealToken(LVal, RBRACK, "]");
    }
}

int processLVal(Node* LVal, int* Mode) { // 返回调用的类型
    int i = 0;
    int varTypeVal;
    char varName[128];

    int arrayIdx[2] = {CONSTEXP, 0}; //用于计算数组下标
    int where[2] = {0, 0};

    strcpy(varName, LVal->children[i]->content);
    varTypeVal = canVarUsed(varName, where);
    
    // error c
    if (varTypeVal == EMPTY) {
        int errorLine = tokens[LVal->ndTkIdx].tkLine;
        setErrors(errorLine, 'c');
    }

    processToken(LVal->children[i++], "IDENFR");
    if (i != LVal->childCount && strcmp(LVal->children[i]->content, "[") == 0) {
        // 调用数组元素
        if (varTypeVal == INTARRAY) varTypeVal = INT;
        if (varTypeVal == STATICINTARRAY) varTypeVal = STATICINT;
        if (varTypeVal == CONSTINTARRAY) varTypeVal = CONSTINT;

        processToken(LVal->children[i++], "LBRACK");
        processExp(LVal->children[i++], arrayIdx);
        if (LVal->ndError == false) processToken(LVal->children[i++], "RBRACK");
    }


    if (Mode[0] == CONSTEXP) { // 需要求值
        Notation* nt;
        if (where[1] == -1) nt = symbolTable->globalVars[where[0]];  // 在全局变量
        else nt = symbolTable->funcSymMap[symbolTable->functionDefSize - 1]->ntMap[where[0]][where[1]];
        if (arrayIdx[1] < nt->valueSize) Mode[1] = nt->value[arrayIdx[1]]; // 若不是数组元素，则就是第一个
        else printf("index out of range, From LVar!\n");
    }

    return varTypeVal;
}

int LLVMLVal(Node* LVal, int* Mode, int needLoad) {
    int mode[2];
    int flag = 0, flag1 = 0;
    int size, type;
    for (int i = module->varStack->head; i>=0; i--) {
        VarsStackElement* e = module->varStack->stack[i];
        if (e->type == -1) continue;
        if (e->ntMapI == -2 && e->ntMapJ == -2) continue;
        Notation* nt = symbolTable->funcSymMap[funcDefIdx]->ntMap[e->ntMapI][e->ntMapJ];
        size = nt->valueSize;
        if (strcmp(LVal->children[0]->content, nt->name) == 0) {
            mode[0] = (e->type == 1) ? SOURCE_STATIC : SOURCE_LOCAL; 
            mode[1] = e->varNum;
            type = (nt->typeVal == INT || nt->typeVal == CONSTINT || nt->typeVal == STATICINT) ? LLVM__I32 : LLVM__I32_ARRAY;
            flag = 1;
            if (e->ntMapI == 0 && e->ntMapJ < module->functions[funcDefIdx]->functionAramsSize) flag1 = 1; // 是函数形参
            if (flag1 && type == LLVM__I32_ARRAY) type = LLVM__I32_PTR;
            break;
        }
    }
    if (flag == 0) {
        for (int i = module->globalVarsSize - 1; i>=0; i--) {
            if (strcmp(LVal->children[0]->content, module->globalVars[i]->varName) == 0) {
                mode[0] = SOURCE_GLOBAL; mode[1] = i;
                type = (module->globalVars[i]->varType == LLVM__I32_ARRAY) ? LLVM__I32_ARRAY : LLVM__I32;
                size = module->globalVars[i]->valuesSize;
                break;
            }
        }
    }
    Mode[0] = mode[0]; Mode[1] = mode[1];

    if (LVal->childCount > 1) {
        LLVMExp(LVal->children[2], Mode);
        // %e = getelementptr [size x i32], [size x i32]* %x, i32 0, i32 i
        int aram_e = module->functions[funcDefIdx]->functionAramIdx++;
        TV.type_Type[0] = TV.type_Type[1] = (flag1 == 1) ? LLVM__I32 : LLVM__I32_ARRAY;
        TV.type_Size[0] = TV.type_Size[1] = (flag1 == 1) ? 1 : size;  
        TV.type_Type[2] = TV.type_Type[3] = LLVM__I32; 
        TV.type_Size[2] = TV.type_Size[3] = 1;
        TV.value_Source[0] = SOURCE_LOCAL; TV.value_Index[0] = aram_e; 
        TV.value_Source[1] = mode[0]; TV.value_Index[1] = mode[1];
        TV.value_Source[2] = SOURCE_CONSTNUM; TV.value_Index[2] = 0;
        TV.value_Source[3] = Mode[0]; TV.value_Index[3] = Mode[1];
        if (flag1 == 1) {
            TV.value_Source[2] = Mode[0]; TV.value_Index[2] = Mode[1];
            Instruction* instruction = newInstrution(LLVM__GETELEMENTPTR, INS_FIRST_FORM, 3, 3, INS_NO_COND, LLVM__inbounds, NULL);
            addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);
        } else {
            Instruction* instruction = newInstrution(LLVM__GETELEMENTPTR, INS_FIRST_FORM, 4, 4, INS_NO_COND, LLVM__inbounds, NULL);
            addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);
        }
    
        type = LLVM__I32;
        Mode[0] = SOURCE_LOCAL; Mode[1] = aram_e;
    }

    
    // %result = load <type>, <type>* <ptr>
    if (needLoad && type != LLVM__I32_ARRAY) {
        int aram_r = module->functions[funcDefIdx]->functionAramIdx++;
        TV.type_Type[0] = TV.type_Type[1] = type;
        TV.type_Size[0] = TV.type_Size[1] = size;
        TV.value_Source[0] = SOURCE_LOCAL; TV.value_Index[0] = aram_r;
        TV.value_Source[1] = Mode[0]; TV.value_Index[1] = Mode[1];
        Instruction* instruction = newInstrution(LLVM__LOAD, INS_FIRST_FORM, 2, 2, INS_NO_COND, INS_NO_MODIFIER, NULL);
        addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);

        Mode[0] = SOURCE_LOCAL; Mode[1] = aram_r;

        pushStack(-2, -2, 0, aram_r, type, size);
    }
    
    return 0;
}