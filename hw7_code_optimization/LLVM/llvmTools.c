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

    initialVarsStack();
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
    } else declare->declareAramsType = NULL;
    return declare;
}

void addStringConst(char* String) {
    StringConst* stringConst = malloc(sizeof(StringConst));
    stringConst->stringModifier = LLVM__private__unnamed_addr__constant;
    stringConst->stringNameCount = stringNameCount++;
    stringConst->stringType = LLVM__I8_ARRAY;

    stringConst->stringSize = strlen(String) + 1; // 末尾加 \0
    for (int i = 0; i < strlen(String) - 1; i++) {  // \n 算一个
        if (String[i] == '\\' && String[i + 1] == 'n') {
            stringConst->stringSize--;
            i++;
        }
    }   

    if (stringConst->stringSize) {
        stringConst->string = malloc((stringConst->stringSize + 64) * sizeof(char));
        memset(stringConst->string, 0, stringConst->stringSize + 64);
        strcpy(stringConst->string, String);
    } else stringConst->string = NULL;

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
            (symbolTable->globalVars[i]->typeVal == CONSTINTARRAY  || symbolTable->globalVars[i]->typeVal ==  STATICINTARRAY || symbolTable->globalVars[i]->typeVal == INTARRAY) ? LLVM__I32_ARRAY : -1;
        module->globalVars[i]->valuesSize = symbolTable->globalVars[i]->valueSize;
        if (module->globalVars[i]->valuesSize) {
            module->globalVars[i]->values = malloc(module->globalVars[i]->valuesSize * sizeof(int));
            for (int j = 0; j < module->globalVars[i]->valuesSize; j++) 
                module->globalVars[i]->values[j] = symbolTable->globalVars[i]->value[j];
        } else module->globalVars[i]->values = NULL;
        module->globalVars[i]->isAllzero = symbolTable->globalVars[i]->isAllZero;
    }
}

void addStaticVar(int FuncDefIdx, int ntMapI, int ntMapJ) {
    StaticVar* staticVar = malloc(sizeof(StaticVar));
    staticVar->varModifier = LLVM__internal__global;

    //strcpy(staticVar->funcName, symbolTable->functionDefs[FuncDefIdx]->name);
    //staticVar->depth = ntMapI;
    Notation* nt = symbolTable->funcSymMap[FuncDefIdx]->ntMap[ntMapI][ntMapJ];
    char temp[300];
    sprintf(temp, "%s.%s.%d", symbolTable->functionDefs[FuncDefIdx]->name, nt->name, ntMapI);
    strcpy(staticVar->varName, temp);

    staticVar->varType = 
        (nt->typeVal ==  STATICINT)      ? LLVM__I32 :
        (nt->typeVal ==  STATICINTARRAY) ? LLVM__I32_ARRAY : -1;
    staticVar->valuesSize = nt->valueSize;
    if (staticVar->valuesSize) {
        staticVar->values = malloc(staticVar->valuesSize * sizeof(int));
        for (int i = 0; i < staticVar->valuesSize; i++)
            staticVar->values[i] = nt->value[i];
    } else staticVar->values = NULL;
    staticVar->isAllzero = nt->isAllZero;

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
        } else module->functions[i]->functionArams = NULL;
        module->functions[i]->functionAramIdx = symbolTable->functionDefs[i]->funcFParamsCount + 1; 
        module->functions[i]->functionLabelIdx = 1; // 标签从1开始

        module->functions[i]->insidesCapacity = 128;
        module->functions[i]->insidesSize = 0;
        module->functions[i]->insides = malloc(128 * sizeof(FuncInside*));

        module->functions[i]->basicBlocksSize = 0;
        module->functions[i]->basicBlocksCapacity = 16;
        module->functions[i]->basicBlocks = malloc(module->functions[i]->basicBlocksCapacity * sizeof(BasicBlock*));   
        
        module->functions[i]->functionLevelQueue = malloc(2 * sizeof(int *));
        module->functions[i]->functionLevelQueue[0] = malloc(MAXFUNCTIONLEVELSIZE * 2 * sizeof(int));
        module->functions[i]->functionLevelQueue[1] = malloc(MAXFUNCTIONLEVELSIZE * 2 * sizeof(int));
        module->functions[i]->functionLevelQueueBegin = 0;
        module->functions[i]->functionLevelQueueEnd = 0;

        module->functions[i]->isCalled = 0;    // 默认没有被调用
    }
}

BasicBlock* addBasicBlock(int FuncIdx, int startIdx, int endIdx) {
    BasicBlock* basicBlock = malloc(sizeof(BasicBlock));
    basicBlock->startIdx = startIdx;
    basicBlock->endIdx = endIdx;

    basicBlock->instructionsSize = 0;
    basicBlock->instructionsCapacity = 64;
    basicBlock->instructions = malloc(basicBlock->instructionsCapacity * sizeof(Instruction*));

    basicBlock->nextBlock[0] = -1;
    basicBlock->nextBlock[1] = -1;

    basicBlock->labelInstruction = newInstrution(LLVM__LABEL, INS_FIRST_FORM, 0, 1, INS_NO_COND, INS_IS_NOT_LABEL, NULL);

    // 中端优化
    basicBlock->isInLoop = 0;   // 默认该块不在循环

    if (module->functions[FuncIdx]->basicBlocksSize >= module->functions[FuncIdx]->basicBlocksCapacity) {
        module->functions[FuncIdx]->basicBlocksCapacity *= 2;
        module->functions[FuncIdx]->basicBlocks = realloc(module->functions[FuncIdx]->basicBlocks, module->functions[FuncIdx]->basicBlocksCapacity * sizeof(BasicBlock*));
        if (module->functions[FuncIdx]->basicBlocks == NULL) printf("basicBlocks Memory allocation failed!\n");
    }

    module->functions[FuncIdx]->basicBlocks[module->functions[FuncIdx]->basicBlocksSize] = basicBlock;
    module->functions[FuncIdx]->basicBlocksSize++;

    return basicBlock;
}

FuncInside* addFuncInside(Node* node, int isJR, int label, char* content, int typeVal) {
    FuncInside* inside = malloc(sizeof(FuncInside));
    inside->index = module->functions[funcDefIdx]->insidesSize; // 从零开始
    inside->node = malloc(sizeof(Node));
    inside->node = node;
    inside->isJR = isJR;
    inside->label = label;
    inside->label2 = NO_LABEL;
    inside->isEntry = 0;
    inside->typeVal = typeVal;

    // 中端优化
    inside->loopType = NOT_LOOP;

    strcpy(inside->content, content);
    
    if (module->functions[funcDefIdx]->insidesSize >= module->functions[funcDefIdx]->insidesCapacity) {
        module->functions[funcDefIdx]->insidesCapacity *= 2;
        module->functions[funcDefIdx]->insides = realloc(module->functions[funcDefIdx]->insides, module->functions[funcDefIdx]->insidesCapacity * sizeof(FuncInside*));
        if (module->functions[funcDefIdx]->insides == NULL) printf("funcInside Memory allocation failed!\n");
    }

    module->functions[funcDefIdx]->insides[module->functions[funcDefIdx]->insidesSize] = inside;
    module->functions[funcDefIdx]->insidesSize++;

    return inside;
}


void addOKFuncInside(FuncInside* inside) {
    if (module->functions[funcDefIdx]->insidesSize >= module->functions[funcDefIdx]->insidesCapacity) {
        module->functions[funcDefIdx]->insidesCapacity *= 2;
        module->functions[funcDefIdx]->insides = realloc(module->functions[funcDefIdx]->insides, module->functions[funcDefIdx]->insidesCapacity * sizeof(FuncInside*));
        if (module->functions[funcDefIdx]->insides == NULL) printf("funcInside Memory allocation failed!\n");
    }

    module->functions[funcDefIdx]->insides[module->functions[funcDefIdx]->insidesSize] = inside;
    module->functions[funcDefIdx]->insidesSize++;
}

void addFuncInsideLabel(FuncInside* inside, int label) {
    if (inside->isJR != NO_JR) {
        if (inside->label == NO_LABEL) {
            inside->label = label;
            char temp[64];
            memset(temp, 0, 64);
            sprintf(temp, "%d", inside->label);
            strcat(inside->content, " ");
            strcat(inside->content, temp);
        } else {
            inside->label2 = label;
            char temp[64];
            memset(temp, 0, 64);
            sprintf(temp, "%d", inside->label2);
            strcat(inside->content, " ");
            strcat(inside->content, temp);
        }
    } else printf("NO_JR! SHOULD NOT HAVE LABEL! content:%s\n", inside->content);
}


void LLVMBasicBlock() {
    getBasicBlockEntry();
    getBasicBlocks();
    getBasicBlocksNextBlocks();
}


void getBasicBlockEntry() {
    for (int i = 0; i < module->functionsSize; i++) {
        FuncInside** insides = module->functions[i]->insides;
        for (int j = 0; j < module->functions[i]->insidesSize; j++) {
            if (j == 0) insides[j]->isEntry = 1;  // 第一条语句

            if (insides[j]->isJR != NO_JR && insides[j]->typeVal != LLVM__RETURNSTMT) {
                if (insides[j]->label >= module->functions[i]->insidesSize) continue;

                insides[insides[j]->label]->isEntry = 1;  // 跳转到的第一条语句
                if (insides[j]->label2 != NO_LABEL) insides[insides[j]->label2]->isEntry = 1;

                if (j != module->functions[i]->insidesSize - 1) insides[j + 1]->isEntry = 1; // 跳转语句之后的第一条语句
            } 

            if (insides[j]->typeVal == LLVM__RETURNSTMT) {
                if (j != module->functions[i]->insidesSize - 1) insides[j + 1]->isEntry = 1; // 返回语句之后的第一条语句
            }
        }
    }
}

void getBasicBlocks() {
    int EntryIdx;
    for (int i = 0; i < module->functionsSize; i++) {
        FuncInside** insides = module->functions[i]->insides;
        EntryIdx = 0;
        if (module->functions[i]->insidesSize == 1) {
            if (insides[0]->isJR == NO_JR && insides[0]->typeVal != LLVM__RETURNSTMT) 
                printf("basic block must end with JR or RETURN! funcIdx:%d, InsideIdx:%d\n", i, 0);
            addBasicBlock(i, 0, 0); // 只有一条指令的情况
        }

        for (int j = 1; j < module->functions[i]->insidesSize; j++) {   // 跳过最开始
            if (insides[j]->isEntry) {
                if (insides[j - 1]->isJR == NO_JR) printf("basic block must end with JR or RETURN! funcIdx:%d, InsideIdx:%d\n", i, j - 1);
                addBasicBlock(i, EntryIdx, j - 1);
                EntryIdx = j;
            } 
            if (j == module->functions[i]->insidesSize - 1) addBasicBlock(i, EntryIdx, j);
        }
    }   
}

void getBasicBlocksNextBlocks() {
    for (int i = 0; i < module->functionsSize; i++) {
        FuncInside** insides = module->functions[i]->insides;
        for (int j = 0; j < module->functions[i]->basicBlocksSize - 1; j++) {   // 最后一个基本块没有下一个基本块            
            BasicBlock* basicBlock = module->functions[i]->basicBlocks[j];

            if (insides[basicBlock->endIdx]->isJR == NOCOND_JR) {
                for (int k = 0; k < module->functions[i]->basicBlocksSize; k++) {
                    if (module->functions[i]->basicBlocks[k]->startIdx == insides[basicBlock->endIdx]->label) {
                        basicBlock->nextBlock[0] = k;
                    }
                    if (insides[basicBlock->endIdx]->label2 != NO_LABEL && module->functions[i]->basicBlocks[k]->startIdx == insides[basicBlock->endIdx]->label2) {   
                        basicBlock->nextBlock[1] = k;
                    }
                }
            } 

            if (insides[basicBlock->endIdx]->isJR == COND_JR) {
                for (int k = 0; k < module->functions[i]->basicBlocksSize; k++) {
                    if (module->functions[i]->basicBlocks[k]->startIdx == insides[basicBlock->endIdx]->label) 
                        basicBlock->nextBlock[0] = k;    
                    if (module->functions[i]->basicBlocks[k]->startIdx == insides[basicBlock->endIdx]->label2)
                        basicBlock->nextBlock[1] = k;
                }    
            }
        }
    }    
}


void initialVarsStack() {
    module->varStack = malloc(sizeof(VarsStack));
    module->varStack->head = -1;    // 初始栈顶为-1
    module->varStack->levelIndexHead = -1;
    module->varStack->levelIndexStack = malloc(MAXFUNCTIONLEVELSIZE * sizeof(int));
    module->varStack->stack = malloc(MAXVARSSTACKSIZE * sizeof(VarsStackElement*));
}

VarsStackElement* newVarsStackElement(int ntMapI, int ntMapJ, int varNum, int type, int Type_type, int Type_size) {
    VarsStackElement* new = malloc(sizeof(VarsStackElement));
    new->ntMapI = ntMapI;
    new->ntMapJ = ntMapJ;
    new->varNum = varNum;
    new->type = type;
    new->Type_type = Type_type;
    new->Type_size = Type_size;
    return new;
}

void pushStack(int ntMapI, int ntMapJ, int type, int varNum, int Type_type, int Type_size) { // 入栈
    //printf("    IN STACK!\n");
    if (ntMapI == -1 && ntMapJ == -1) { // 此时作为层级标志
        module->varStack->head++;
        module->varStack->stack[module->varStack->head] = newVarsStackElement(-1, -1, -1, -1, -1, -1);
        module->varStack->levelIndexHead++;
        module->varStack->levelIndexStack[module->varStack->levelIndexHead] = module->varStack->head;

        funcDepth++;    //层级数自增
    } else {    // 此时是真的局部变量
        module->varStack->head++;
        module->varStack->stack[module->varStack->head] = newVarsStackElement(ntMapI, ntMapJ, varNum, type, Type_type, Type_size);
    }
}

void popStack() { // 出栈(一个层级一起出)
    //printf("    OUT STACK!\n");
    for (; module->varStack->head >= module->varStack->levelIndexStack[module->varStack->levelIndexHead]; module->varStack->head--) {
        free(module->varStack->stack[module->varStack->head]);
    }
    module->varStack->levelIndexStack[module->varStack->levelIndexHead] = 0;
    module->varStack->levelIndexHead--;

    // 层级数减少
    funcDepth--;
}


void addInstructionToBasicBlock(BasicBlock* basicBlock, Instruction* instruction) {
    if (basicBlock->instructionsSize >= basicBlock->instructionsCapacity) {
        basicBlock->instructionsCapacity *= 2;
        basicBlock->instructions = realloc(basicBlock->instructions, basicBlock->instructionsCapacity * sizeof(Instruction*));
        if (basicBlock->instructions == NULL) printf("Instructions Memory allocation failed!\n");
    }

    basicBlock->instructions[basicBlock->instructionsSize++] = instruction;
}

Instruction* newInstrution(int opCode, int form, int typesSize, int valuesSize, int cond, int modifier, char* extra) {
    Instruction* instruction = malloc(sizeof(Instruction));
    instruction->opCode = opCode;
    instruction->form = form;
    instruction->typesSize = typesSize;
    for (int i = 0; i < typesSize; i++) {
        instruction->type_Type[i] = TV.type_Type[i];
        instruction->type_Size[i] = TV.type_Size[i];
        //printf("type_0:%d type_1:%d\n",instruction->type_Type[i], instruction->type_Size[i]);
    }

    instruction->valuesSize = valuesSize;
    for (int i = 0; i < instruction->valuesSize; i++) {
        instruction->value_Source[i] = TV.value_Source[i];
        instruction->value_Index[i] = TV.value_Index[i];
        //printf("values_0:%d values_1:%d\n",instruction->value_Source[i], instruction->value_Index[i]);
    }

    instruction->cond = cond; 
    instruction->modifier = modifier;
    if (extra) strcpy(instruction->extra, extra);
    else strcpy(instruction->extra, "");

    return instruction;
}

Instruction* copyInstrution(Instruction* ins) {
    Instruction* newIns = malloc(sizeof(Instruction));

    newIns->opCode = ins->opCode;
    newIns->form = ins->form;
    newIns->typesSize = ins->typesSize;
    for (int i = 0; i < newIns->typesSize; i++) {
        newIns->type_Type[i] = ins->type_Type[i];
        newIns->type_Size[i] = ins->type_Size[i];
    }
    newIns->valuesSize = ins->valuesSize;
    for (int i = 0; i < newIns->valuesSize; i++) {
        newIns->value_Source[i] = ins->value_Source[i];
        newIns->value_Index[i] = ins->value_Index[i];
    }
    newIns->cond = ins->cond;
    newIns->modifier = ins->modifier;
    if (strlen(ins->extra)) strcpy(newIns->extra, ins->extra);
    
    return newIns;
}