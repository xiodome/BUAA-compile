#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include"../global.h"

int stringConstsCapacity = 16;
int staticVarsCapacity = 16;
int stringNameCount = 0;    // 用于字符串常量命名

void initialModule() {
    module = malloc(sizeof(Module));

    initialDeclares();

    module->stringConstsSize = 0;
    module->stringConsts = malloc(stringConstsCapacity * sizeof(StringConst*));

    initialGlobalVars();

    module->staticVarsSize = 0;
    module->staticVars = malloc(staticVarsCapacity * sizeof(StaticVar*));

    initialFunctions();
}

void initialDeclares() {
    module->declaresSize = 4;
    module->declares = malloc(4 * sizeof(Declare*));

    // declare i32 @getint()          ; 读取一个整数
    module->declares[0] = newDeclare(LLVM__I32, "getint", 0, NULL);
    // declare void @putint(i32)      ; 输出一个整数
    int aramsPutint[1] = {LLVM__I32};
    module->declares[1] = newDeclare(LLVM__VOID, "putint", 1, aramsPutint);
    // declare void @putch(i32)       ; 输出一个字符
    int aramsPutch[1] = {LLVM__I32};
    module->declares[2] = newDeclare(LLVM__VOID, "putch", 1, aramsPutch);
    // declare void @putstr(i8*)      ; 输出字符串
    int aramsPutstr[1] = {LLVM__I8_PTR};
    module->declares[3] = newDeclare(LLVM__VOID, "putstr", 1, aramsPutstr);
}

Declare* newDeclare(int DeclareType, char* DeclareName, int DeclareAramsSize, int* DeclareAramsType) {
    Declare* declare = malloc(sizeof(Declare));
    declare->declareModifier = LLVM__dso_local;
    declare->declareType = DeclareType;
    strcpy(declare->declareName, DeclareName);
    declare->declareAramsSize = DeclareAramsSize;
    if (DeclareAramsSize) {
        declare->declareAramsType = malloc(DeclareAramsSize * sizeof(int));
        for (int i = 0; i < DeclareAramsSize; i++) 
            declare->declareAramsType[i] = DeclareAramsType[i];
    }    
    return declare;
}

void addStringConst(int StringSize, char* String) {
    StringConst* stringConst = malloc(sizeof(StringConst));
    stringConst->stringModifier = LLVM__private__unnamed_addr__constant;
    stringConst->stringNameCount = stringNameCount++;
    stringConst->stringType = LLVM__I8_PTR;
    stringConst->stringSize = StringSize;
    stringConst->string = NULL;
    if (stringConst->stringSize) {
        stringConst->string = malloc(stringConst->stringSize * sizeof(char));
        memset(stringConst->string, 0, stringConst->stringSize);
        strcpy(stringConst->string, String);
    }

    if (module->stringConstsSize >= stringConstsCapacity) {
        stringConstsCapacity *= 2;
        module->stringConsts = realloc(module->stringConsts, stringConstsCapacity * sizeof(StringConst*));
        if (module->stringConsts == NULL) printf("stringConsts Memory allocation failed!\n");
    }

    module->stringConsts[module->stringConstsSize] = stringConst;
    module->stringConstsSize++;
}

void initialGlobalVars() {
    module->globalVarsSize = symbolTable->globalVarSize;
    module->globalVars = malloc(module->globalVarsSize * sizeof(GlobalVar*));

    for (int i = 0; i < module->globalVarsSize; i++) {
        module->globalVars[i] = malloc(sizeof(GlobalVar));
        module->globalVars[i]->varModifier = 
            (symbolTable->globalVars[i]->typeVal == CONSTINT  || symbolTable->globalVars[i]->typeVal ==  CONSTINTARRAY) ? LLVM__dso_local__constant :
            (symbolTable->globalVars[i]->typeVal == STATICINT || symbolTable->globalVars[i]->typeVal == STATICINTARRAY) ? LLVM__internal__global    :
            (symbolTable->globalVars[i]->typeVal == INT       || symbolTable->globalVars[i]->typeVal ==  INTARRAY)      ? LLVM__dso_local__global   : -1;
        strcpy(module->globalVars[i]->varName, symbolTable->globalVars[i]->name);
        module->globalVars[i]->varType = 
            (symbolTable->globalVars[i]->typeVal == CONSTINT       || symbolTable->globalVars[i]->typeVal ==  STATICINT      || symbolTable->globalVars[i]->typeVal == INT)      ? LLVM__I32 :
            (symbolTable->globalVars[i]->typeVal == CONSTINTARRAY  || symbolTable->globalVars[i]->typeVal ==  STATICINTARRAY || symbolTable->globalVars[i]->typeVal == INTARRAY) ? LLVM__I32_PTR : -1;
        module->globalVars[i]->valuesSize = symbolTable->globalVars[i]->valueSize;
        if (module->globalVars[i]->valuesSize) {
            module->globalVars[i]->values = malloc(module->globalVars[i]->valuesSize * sizeof(int));
            for (int j = 0; j < module->globalVars[i]->valuesSize; j++) 
                module->globalVars[i]->values[j] = symbolTable->globalVars[i]->value[j];
        }       
    }
}

void addStaticVar(int FuncDefIdx, int ntMapI, int ntMapJ) {
    StaticVar* staticVar = malloc(sizeof(StaticVar));
    staticVar->varModifier = LLVM__internal__global;
    strcpy(staticVar->funcName, symbolTable->functionDefs[FuncDefIdx]->name);
    Notation* nt = symbolTable->funcSymMap[FuncDefIdx]->ntMap[ntMapI][ntMapJ];
    strcpy(staticVar->varName, nt->name);
    staticVar->depth = ntMapI;
    staticVar->varType = 
        (nt->typeVal ==  STATICINT)      ? LLVM__I32 :
        (nt->typeVal ==  STATICINTARRAY) ? LLVM__I32_PTR : -1;
    staticVar->valuesSize = nt->valueSize;
    staticVar->values = NULL;
    if (staticVar->valuesSize) {
        staticVar->values = malloc(staticVar->valuesSize * sizeof(int));
        for (int i = 0; i < staticVar->valuesSize; i++)
            staticVar->values[i] = nt->value[i];
    }

    if (module->staticVarsSize >= staticVarsCapacity) {
        staticVarsCapacity *= 2;
        module->staticVars = realloc(module->staticVars, staticVarsCapacity * sizeof(StaticVar*));
        if (module->staticVars == NULL) printf("staticVars Memory allocation failed!\n");
    }

    module->staticVars[module->staticVarsSize] = staticVar;
    module->staticVarsSize++;
}


void initialFunctions() {
    module->functionsSize = symbolTable->functionDefSize;
    module->functions = malloc(module->functionsSize * sizeof(Function*));

    for (int i = 0; i < module->functionsSize; i++) {
        module->functions[i] = malloc(sizeof(Function));
        module->functions[i]->functionModifier = LLVM__dso_local;
        module->functions[i]->returnType = 
            (symbolTable->functionDefs[i]->typeVal == VOIDFUNC) ? LLVM__VOID :
            (symbolTable->functionDefs[i]->typeVal == INTFUNC ) ? LLVM__I32  : -1;
        strcpy(module->functions[i]->functionName, symbolTable->functionDefs[i]->name);
        module->functions[i]->functionAramsSize = symbolTable->functionDefs[i]->funcFParamsCount;
        if (module->functions[i]->functionAramsSize) {
            module->functions[i]->functionArams = malloc(module->functions[i]->functionAramsSize * sizeof(int));
            for (int j = 0; j < module->functions[i]->functionAramsSize; j++)
                module->functions[i]->functionArams[j] = 
                    (symbolTable->funcSymMap[i]->ntMap[0][j]->typeVal == INT) ?      LLVM__I32 :
                    (symbolTable->funcSymMap[i]->ntMap[0][j]->typeVal == INTARRAY) ? LLVM__I32_PTR : -1;
        }
        module->functions[i]->functionAramIdx = 0; 
        module->functions[i]->basicBlocksSize = 0;
        module->functions[i]->basicBlocksCapacity = 8;
        module->functions[i]->basicBlocks = malloc(module->functions[i]->basicBlocksCapacity * sizeof(BasicBlock*));              
    }
}

BasicBlock* newBasicBlock() {
    BasicBlock* basicBlock = malloc(sizeof(BasicBlock));
    basicBlock->instructionsSize = 0;
    basicBlock->instructionsCapacity = 32;
    basicBlock->instructions = malloc(basicBlock->instructionsCapacity * sizeof(Instruction*));

    return basicBlock;
}