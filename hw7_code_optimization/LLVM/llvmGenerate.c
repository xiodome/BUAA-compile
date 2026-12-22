#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include"../global.h"

/*--------------GLOBAL--------------*/
int funcDepth = -1;  // 当前处理的函数所在层次
int funcBasicBlockIdx = 0; // 当前处理到的基本块号
struct INS_TV TV = {0};


void LLVMGenerate() {   // 生成最终代码的主函数
    funcDefIdx = symbolTable->functionDefSize - 1; // 从main函数开始反向生成
    
    for (; funcDefIdx >= 0; funcDefIdx--) {
        Function* func = module->functions[funcDefIdx];

        if (func->isCalled == 0) continue;  // 没有被调用过，不用生成代码

        funcBasicBlockIdx = 0; //归零

        int isInLoop = 0;   // 该基本块是否在循环内

        for (; funcBasicBlockIdx < func->basicBlocksSize; funcBasicBlockIdx++) {   // 按基本块的单位来处理
            for (int k = func->basicBlocks[funcBasicBlockIdx]->startIdx; k <= func->basicBlocks[funcBasicBlockIdx]->endIdx; k++) {  
                //printf("        now is %d, func:%s\n",k,module->functions[funcDefIdx]->functionName);
                
                // 中端优化
                if (func->insides[k]->loopType == LOOP_HEAD) isInLoop++;
                if (isInLoop > 0 && func->insides[k]->typeVal != LLVM__BREAK_JR_NOCOND) // 对于break所在块是不在循环内的
                    func->basicBlocks[funcBasicBlockIdx]->isInLoop = 1;
                if (func->insides[k]->loopType == LOOP_TAIL) isInLoop--;

                dealInside(k);  // 一个函数至少一个基本块、一个基本块至少一条Inside
                
            }
        }

        // 验证函数处理是否正确
        if (funcDepth != -1) 
            printf("func:{%s} Level does not match!\n", symbolTable->functionDefs[funcDefIdx]->name);
        if (func->basicBlocksSize && module->functions[funcDefIdx]->functionLevelQueueBegin != module->functions[funcDefIdx]->functionLevelQueueEnd)
            printf("func:{%s} Queue does not match! begin:%d, end:%d\n", symbolTable->functionDefs[funcDefIdx]->name,
                module->functions[funcDefIdx]->functionLevelQueueBegin, module->functions[funcDefIdx]->functionLevelQueueEnd);
        if (module->varStack->head != -1 || module->varStack->levelIndexHead != -1)
            printf("Stack does not match after func{%s}!\n", symbolTable->functionDefs[funcDefIdx]->name);
    }
}


void dealInside(int insideIdx) {
    int** queue = module->functions[funcDefIdx]->functionLevelQueue;
    if (insideIdx == 0) {   // 若是第一条，要将全部之前的空作用域跳过
        // 先跳过第一条 IN -1, 同时将函数形参入栈
        pushStack(-1, -1, -1, -1, -1, -1);
        module->functions[funcDefIdx]->functionLevelQueueBegin++;
        //for (int i = 0; i < symbolTable->functionDefs[funcDefIdx]->funcFParamsCount; i++) pushStack(0, i, 0, module->functions[funcDefIdx]->functionAramIdx++);

        while (queue[0][module->functions[funcDefIdx]->functionLevelQueueBegin] == -1) {
            if (queue[1][module->functions[funcDefIdx]->functionLevelQueueBegin] == STACK_LEVEL_IN) pushStack(-1, -1, -1, -1, -1, -1);
            if (queue[1][module->functions[funcDefIdx]->functionLevelQueueBegin] == STACK_LEVEL_OUT) popStack(); 
            module->functions[funcDefIdx]->functionLevelQueueBegin++;
        }
    }

    //printf("%d  %s\n", module->functions[funcDefIdx]->insides[insideIdx]->index, module->functions[funcDefIdx]->insides[insideIdx]->content);
    InsideToInstruction(insideIdx);

    while (queue[0][module->functions[funcDefIdx]->functionLevelQueueBegin] == insideIdx) { // 处理层级变换
        if (queue[1][module->functions[funcDefIdx]->functionLevelQueueBegin] == STACK_LEVEL_IN) {
            pushStack(-1, -1, -1, -1, -1, -1);
            module->functions[funcDefIdx]->functionLevelQueueBegin++;
        } else if (queue[1][module->functions[funcDefIdx]->functionLevelQueueBegin] == STACK_LEVEL_OUT) {
            popStack(); 
            module->functions[funcDefIdx]->functionLevelQueueBegin++;
        } else break;
    }
}

void InsideToInstruction(int insideIdx) {
    FuncInside* inside = module->functions[funcDefIdx]->insides[insideIdx];
    int typeVal = inside->typeVal;
    if (typeVal == LLVM__FOR_JR_COND || typeVal == LLVM__IF_JR_COND) return; // 在dealCondInside一并处理了
    if (typeVal >= LLVM__CONSTDEF && typeVal <= LLVM__VARDEF) dealDefineInside(inside);
    else if (typeVal == LLVM__FUNCFPARAM) dealFUNCFPARAM(insideIdx);
    else if (typeVal >= LLVM__FOR_COND && typeVal <= LLVM__IF_COND) {
        FuncInside* COND_inside = inside;
        FuncInside* JR_COND_inside = module->functions[funcDefIdx]->insides[insideIdx + 1];
        dealCondInside(COND_inside, JR_COND_inside);
    }
    else if (typeVal >= LLVM__BREAK_JR_NOCOND && typeVal <= LLVM__IF_JR_NOCOND) dealNoCondJumpInside(inside);
    
    else if (typeVal >= LLVM__FOR_STMT_1 && typeVal <= LLVM__RETURNSTMT) dealStmtInside(inside);
    else printf("unknow FuncInside type:%d!\n", typeVal);
    
}

void dealDefineInside(FuncInside* inside) { // 定义
    Notation* nt = symbolTable->funcSymMap[funcDefIdx]->ntMap[inside->node->locate[0]][inside->node->locate[1]];
    Instruction* instruction;
    int type = (nt->typeVal == INT || nt->typeVal == CONSTINT || nt->typeVal == STATICINT) ? LLVM__I32 : LLVM__I32_ARRAY;

    if (inside->typeVal == LLVM__STATICVARDEF) {
        pushStack(inside->node->locate[0], inside->node->locate[1], 1, module->staticVarsSize, type, nt->valueSize);    // 先将元素压入栈
        addStaticVar(funcDefIdx, inside->node->locate[0], inside->node->locate[1]);
        return;   // 不需要生成指令
    }

    int aram_x = module->functions[funcDefIdx]->functionAramIdx++;
    int mode[2]; 

    pushStack(inside->node->locate[0], inside->node->locate[1], 0, aram_x, type, nt->valueSize);    // 先将元素压入栈

    // %x = alloca (i32 | [[size × i32]])
    TV.type_Type[0] = (nt->typeVal == CONSTINT || nt->typeVal == INT) ? LLVM__I32 : LLVM__I32_ARRAY;
    TV.type_Size[0] = (nt->typeVal == CONSTINT || nt->typeVal == INT) ? 1 : nt->valueSize; 
    TV.value_Source[0] = SOURCE_LOCAL; TV.value_Index[0] = aram_x;
    instruction = newInstrution(LLVM__ALLOCA, INS_FIRST_FORM, 1, 1, INS_NO_COND, INS_NO_MODIFIER, NULL);
    addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);

    if (inside->typeVal == LLVM__VARDEF && inside->node->children[inside->node->childCount - 1]->type != InitValNd) 
        return; // VARDEF 没有Exp


    if (nt->typeVal == CONSTINT || nt->typeVal == INT) {
        // store i32 value, i32* %x
        if (nt->typeVal == CONSTINT) { TV.value_Source[0] = SOURCE_CONSTNUM; TV.value_Index[0] = nt->value[0]; }
        else { // 有Exp的情况
            Node* Exp = inside->node->children[inside->node->childCount - 1]->children[0];
            LLVMExp(Exp, mode);
            TV.value_Source[0] = mode[0]; TV.value_Index[0] = mode[1]; }

        TV.type_Type[0] = TV.type_Type[1] = LLVM__I32; TV.type_Size[0] = TV.type_Size[1] = 1;
        TV.value_Source[1] = SOURCE_LOCAL; TV.value_Index[1] = aram_x;
        instruction = newInstrution(LLVM__STORE, INS_FIRST_FORM, 2, 2, INS_NO_COND, INS_NO_MODIFIER, NULL);
        addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);
    } else {    // 数组形式
        int insCount = (nt->typeVal == CONSTINTARRAY) ? nt->valueSize : getInitValExpCount(inside->node->children[inside->node->childCount - 1]);
        for (int i = 0; i < insCount; i++) {
            // %e = getelementptr [size x i32], [size x i32]* %x, i32 0, i32 i
            int aram_e = module->functions[funcDefIdx]->functionAramIdx++;
            TV.type_Type[1] = TV.type_Type[0] = LLVM__I32_ARRAY; TV.type_Size[1] = TV.type_Size[0] = nt->valueSize;  
            TV.type_Type[3] = TV.type_Type[2] = LLVM__I32; TV.type_Size[3] = TV.type_Size[2] = 1;
            TV.value_Source[0] = TV.value_Source[1] = SOURCE_LOCAL; 
            TV.value_Index[0] = aram_e; TV.value_Index[1] = aram_x;
            TV.value_Source[2] = TV.value_Source[3] = SOURCE_CONSTNUM; 
            TV.value_Index[2] = 0; TV.value_Index[3] = i; 
            instruction = newInstrution(LLVM__GETELEMENTPTR, INS_FIRST_FORM, 4, 4, INS_NO_COND, LLVM__inbounds, NULL);
            addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);

            // store i32 <value>, i32* %e
            if (nt->typeVal == CONSTINTARRAY) { TV.value_Source[0] = SOURCE_CONSTNUM; TV.value_Index[0] = nt->value[i]; }
            else {  // 是Exp的情况
                Node* Exp = inside->node->children[inside->node->childCount - 1]->children[1 + 2 * i];
                LLVMExp(Exp, mode);
                TV.value_Source[0] = mode[0]; TV.value_Index[0] = mode[1]; }
            TV.type_Type[0] = TV.type_Type[1] = LLVM__I32; TV.type_Size[0] = TV.type_Size[1] = 1; 
            TV.value_Source[1] = SOURCE_LOCAL; TV.value_Index[1] = aram_e;
            instruction = newInstrution(LLVM__STORE, INS_FIRST_FORM, 2, 2, INS_NO_COND, INS_NO_MODIFIER, NULL);
            addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);
        }
    }
}


void dealFUNCFPARAM(int insideIdx) {    // 处理函数形参
    int aram_x = module->functions[funcDefIdx]->functionAramIdx++;
    Notation* nt = symbolTable->funcSymMap[funcDefIdx]->ntMap[0][insideIdx];
    if (nt->typeVal == INTARRAY) {  // 形参是数组，不用声明了
        module->functions[funcDefIdx]->functionAramIdx--;
        pushStack(0, insideIdx, 0, insideIdx, LLVM__I32_PTR, 1);  //直接入栈
        return;    
    }
    Instruction* instruction;
    pushStack(0, insideIdx, 0, aram_x, LLVM__I32, 1); // 先压入栈

    // %x = alloca (i32 | i32*)
    TV.type_Type[0] =  (nt->typeVal == INT) ? LLVM__I32 : LLVM__I32_PTR;
    TV.type_Size[0] = 1;
    TV.value_Source[0] = SOURCE_LOCAL; TV.value_Index[0] = aram_x;
    instruction = newInstrution(LLVM__ALLOCA, INS_FIRST_FORM, 1, 1, INS_NO_COND, INS_NO_MODIFIER, NULL);
    addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);

    // store type %r, type* %x;
    TV.type_Type[0] = TV.type_Type[1] = (nt->typeVal == INT) ? LLVM__I32 : LLVM__I32_PTR;
    TV.type_Size[0] = TV.type_Size[1] = 1;
    TV.value_Source[0] = SOURCE_LOCAL; TV.value_Index[0] = insideIdx;
    TV.value_Source[1] = SOURCE_LOCAL; TV.value_Index[1] = aram_x;
    instruction = newInstrution(LLVM__STORE, INS_FIRST_FORM, 2, 2, INS_NO_COND, INS_NO_MODIFIER, NULL);
    addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);
}



void dealCondInside(FuncInside* COND_inside, FuncInside* JR_COND_inside) { // 条件
    int mode[2];
    // 获取跳转标签
    int iftrue_destBlockIdx = module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx]->nextBlock[0];
    int iffalse_destBlockIdx = module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx]->nextBlock[1]; // funcBasicBlockIdx + 1;
    //printf("%d %d\n",jump_destBlockIdx, next_destBlockIdx);
    
    int iftrue_labelNum = getBasicBlockLabelNum(iftrue_destBlockIdx);
    int iffalse_labelNum = getBasicBlockLabelNum(iffalse_destBlockIdx);

    int labelNums[2] = {iftrue_labelNum, iffalse_labelNum};

    LLVMLOrExp(COND_inside->node->children[0], mode, labelNums);
}

void dealNoCondJumpInside(FuncInside* inside) { // 无条件跳转
    int destBlockIdx = module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx]->nextBlock[0];
    int labelNum = getBasicBlockLabelNum(destBlockIdx);
    // br label <label>
    TV.value_Source[0] = SOURCE_LABEL; TV.value_Index[0] = labelNum;
    Instruction* instruction = newInstrution(LLVM__BR, INS_SECOND_FORM, 0, 1, INS_NO_COND, INS_NO_MODIFIER, NULL);
    addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);

    // 还需要给下一个基本块设一个标签，不然就两条跳转语句在一起了有可能
    if (module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx]->nextBlock[1] != -1) {
        destBlockIdx = module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx]->nextBlock[1];
        getBasicBlockLabelNum(destBlockIdx);
    }
    
}

void dealStmtInside(FuncInside* inside) { // 语句
    int mode[2];
    int value_source[128], value_index[128];
    Instruction* instruction;
    switch (inside->typeVal) {
        case LLVM__EMPTYSTMT:
            if (inside->node->children[0]->type == ExpNd) LLVMExp(inside->node->children[0], mode);
            break;
        case LLVM__FOR_STMT_1:
        case LLVM__FOR_STMT_2:
            for (int i = 0; i < getLValStmtCount(inside->node); i++) 
                dealLValStmtInside(inside->node->children[4 * i], inside->node->children[2 + 4 * i]);
            break;
        case LLVM__LVALSTMT:
            dealLValStmtInside(inside->node->children[0], inside->node->children[2]);
            break;
        case LLVM__PRINTFSTMT:;
            int ExpCount = getPrintfStmtExpCount(inside->node);
            int ExpIdx = 0;
            char* str = inside->node->children[2]->content;
            str++; str[strlen(str) - 1] = '\0'; // 去掉前后双引号 
            int valueSize = 0;

            while (*str) {  // 先处理字符串(完成字符串内Exp的处理)
                if (strlen(str) >= 2 && str[0] == '%' && str[1] == 'd') {
                    LLVMExp(inside->node->children[4 + 2 * ExpIdx++], mode);
                    value_source[valueSize] = mode[0]; value_index[valueSize++] = mode[1];
                    str += 2;
                    continue;
                }
                char* stringConst = splitStr(&str);
                if (stringConst == NULL) break;
                int strIdx = 0, flag = 0;
                for (; strIdx < module->stringConstsSize; strIdx++)     // 该字符串是否存在
                    if (strcmp(stringConst, module->stringConsts[strIdx]->string) == 0) {
                        flag = 1; break; } 
                if (flag == 0) addStringConst(stringConst);
                value_source[valueSize] = SOURCE_STRINGCONST; value_index[valueSize++] = strIdx;
                free(stringConst);  
            }

            for (int i = 0; i < valueSize; i++) {   // 后输出字符串信息
                if (value_source[i] == SOURCE_STRINGCONST) {
                    // %t = getelementptr inbounds ([8 x i8], [8 x i8]* @.str, i64 0, i64 0)
                    int aram_t = module->functions[funcDefIdx]->functionAramIdx++;
                    TV.type_Type[0] = TV.type_Type[1] = LLVM__I8_ARRAY; 
                    TV.type_Size[0] = TV.type_Size[1] = module->stringConsts[value_index[i]]->stringSize;
                    TV.type_Type[2] = TV.type_Type[3] = LLVM__I64; 
                    TV.type_Size[2] = TV.type_Size[3] = 1; 
                    TV.value_Source[0] = SOURCE_LOCAL; TV.value_Index[0] = aram_t;
                    TV.value_Source[1] = SOURCE_STRINGCONST; TV.value_Index[1] = value_index[i];
                    TV.value_Source[2] = TV.value_Source[3] = SOURCE_CONSTNUM; 
                    TV.value_Index[2] = TV.value_Index[3] = 0;
                    instruction = newInstrution(LLVM__GETELEMENTPTR, INS_FIRST_FORM, 4, 4, INS_NO_COND, LLVM__inbounds, NULL);
                    addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);

                    // %x(不需要) = call void @putstr(i8* %t)
                    TV.type_Type[0] = LLVM__VOID; TV.type_Size[0] = 0; 
                    TV.type_Type[1] = LLVM__I8_PTR; TV.type_Size[1] = 1;
                    TV.value_Source[0] = SOURCE_LOCAL; TV.value_Index[0] = -1;
                    TV.value_Source[1] = SOURCE_DECLARE; TV.value_Index[1] = 3;
                    TV.value_Source[2] = SOURCE_LOCAL; TV.value_Index[2] = aram_t;
                    instruction = newInstrution(LLVM__CALL, INS_FIRST_FORM, 2, 3, INS_NO_COND, INS_NO_MODIFIER, NULL);
                    addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction); 
                } else {
                    // %x(不需要) = call void @putint(i32 %x)
                    TV.type_Type[0] = LLVM__VOID; TV.type_Size[0] = 0; 
                    TV.type_Type[1] = LLVM__I32; TV.type_Size[1] = 1; 
                    TV.value_Source[0] = SOURCE_LOCAL; TV.value_Index[0] = -1;
                    TV.value_Source[1] = SOURCE_DECLARE; TV.value_Index[1] = 1;
                    TV.value_Source[2] = value_source[i]; TV.value_Index[2] = value_index[i];
                    instruction = newInstrution(LLVM__CALL, INS_FIRST_FORM, 2, 3, INS_NO_COND, INS_NO_MODIFIER, NULL);
                    addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);
                }                
            }
                
            if (ExpCount != ExpIdx) printf("printf format sign does not match!\n");
            break;
        case LLVM__RETURNSTMT:
            // 这里的return可能是自己加的，没有node实体
            if (inside->node == NULL || inside->node->children[1]->type != ExpNd) { // ret void
                instruction = newInstrution(LLVM__RET, INS_SECOND_FORM, 0, 0, INS_NO_COND, INS_NO_MODIFIER, NULL);
            } else { // ret <type> <value>
                LLVMExp(inside->node->children[1], mode);
                TV.type_Type[0] = LLVM__I32; TV.type_Size[0] = 1; 
                TV.value_Source[0] = mode[0]; TV.value_Index[0] = mode[1];
                instruction = newInstrution(LLVM__RET, INS_FIRST_FORM, 1, 1, INS_NO_COND, INS_NO_MODIFIER, NULL);
            }
            addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);

            // 还需要给下一个基本块设一个标签，不然就两条跳转语句在一起了有可能
            if (module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx]->nextBlock[0] != -1) {
                int destBlockIdx = module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx]->nextBlock[0];
                getBasicBlockLabelNum(destBlockIdx);
            }

            break;
        default:
            printf("unknow StmtInside type:%d!\n", inside->typeVal);
            break;
    }
}

void dealLValStmtInside(Node* LVal, Node* Exp) {
    // store i32 %v, i32* %r 
    int mode1[2], mode2[2];
        LLVMLVal(LVal, mode1, 0);
        LLVMExp(Exp, mode2);
        TV.type_Type[0] = TV.type_Type[1] = LLVM__I32;
        TV.type_Size[0] = TV.type_Size[1] = 1;
        TV.value_Source[0] = mode2[0]; TV.value_Index[0] = mode2[1];
        TV.value_Source[1] = mode1[0]; TV.value_Index[1] = mode1[1];
        Instruction* instruction = newInstrution(LLVM__STORE, INS_FIRST_FORM, 2, 2, INS_NO_COND, INS_NO_MODIFIER, NULL);
        addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);
}



int getInitValExpCount(Node* InitVal) {
    if (InitVal->type != InitValNd) {
        printf("this node:%s is not InitVal!\n", InitVal->content);
        return -1; }
    int ExpCount = (InitVal->childCount - 1) / 2;
    return ExpCount;
}

int getLValStmtCount(Node* ForStmt) {
    if (ForStmt->type != ForStmtNd) {
        printf("this node:%s is not ForStmt!\n", ForStmt->content);
        return -1; }
    int LValStmtCount = 0;
    for (int i = 0; i < ForStmt->childCount; i+=4)
        if (ForStmt->children[i]->type == LValNd)
            LValStmtCount++;
    return LValStmtCount;
}

int getPrintfStmtExpCount(Node* PrintfStmt) {
    if (PrintfStmt->type != PrintfStmtNd) {
        printf("this node:%s is not PrintfStmt!\n", PrintfStmt->content);
        return -1; }
    int ExpCount = 0;
    for (int i = 4; i < PrintfStmt->childCount; i+=2)
        if (PrintfStmt->children[i]->type == ExpNd)
            ExpCount++;
    return ExpCount;
}

char* splitStr(char **pstr) {
    char *str = *pstr;
    char *start = str;
    while (*str) {
        if (str[0] == '%' && str[1] == 'd')
            break;
        str++;
    }
    int len = str - start;
    char *prefix = malloc(len + 1);
    memcpy(prefix, start, len);
    prefix[len] = '\0';
    *pstr = str;
    return prefix;
}

int getBasicBlockLabelNum(int blockIdx) {
    if (module->functions[funcDefIdx]->basicBlocks[blockIdx]->labelInstruction->modifier == INS_IS_NOT_LABEL) {
        // 给基本块标签指令加信息
        Instruction* instruction = module->functions[funcDefIdx]->basicBlocks[blockIdx]->labelInstruction;
        instruction->modifier = INS_IS_LABEL;
        instruction->value_Source[0] = SOURCE_LABEL; 
        instruction->value_Index[0] = module->functions[funcDefIdx]->functionLabelIdx++;   
    }
    return module->functions[funcDefIdx]->basicBlocks[blockIdx]->labelInstruction->value_Index[0];
}

int findTTandTSbyVSandVI(int* T, int* V) {
    if (V[0] == SOURCE_CONSTNUM) { T[0] = LLVM__I32; T[1] = 1; }
    else if (V[0] == SOURCE_GLOBAL) { T[0] = module->globalVars[V[1]]->varType; T[1] = module->globalVars[V[1]]->valuesSize; }
    else if (V[0] == SOURCE_STATIC) { T[0] = module->staticVars[V[1]]->varType; T[1] = module->staticVars[V[1]]->valuesSize; }
    else if (V[0] == SOURCE_LOCAL) {
        for (int i = module->varStack->head; i >= 0; i--)
            if (module->varStack->stack[i]->varNum == V[1]) {
                T[0] = module->varStack->stack[i]->Type_type;
                T[1] = module->varStack->stack[i]->Type_size;
                return 0;
            }
        T[0] = LLVM__I32; T[1] = 1;
    } else printf("worng VS & VI\n");
    return 0;
}

