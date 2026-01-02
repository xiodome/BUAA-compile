#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//UnaryExp → PrimaryExp | Ident '(' [FuncRParams] ')' | UnaryOp UnaryExp // c, d, e, j
void dealUnaryExp(Node* UnaryExp) {
    if (isPrimaryExp()) {
        Node* PrimaryExp = initialNode(PrimaryExpNd, "<PrimaryExp>", UnaryExp, "");
        dealPrimaryExp(PrimaryExp);
    } else if (isFuncUsed()) {
        
        dealToken(UnaryExp, IDENFR, tokens[idx].tkName);

        dealToken(UnaryExp, LPARENT, "(");

        if (isFuncRParams()) {
            Node* FuncRParams = initialNode(FuncRParamsNd, "<FuncRParams>", UnaryExp, "");
            dealFuncRParams(FuncRParams);
        }

        //error j
        if (tokens[idx].tkCodeVal != RPARENT) {
            UnaryExp->ndError = true;
            isError = true;
            setErrors(tokens[idx - 1].tkLine, 'j');
            return;
        } 

        dealToken(UnaryExp, RPARENT, ")");
    } else if (isUnaryOp()) {
        Node* UnaryOp = initialNode(UnaryOpNd, "<UnaryOp>", UnaryExp, "");
        dealUnaryOp(UnaryOp);

        Node* TempUnaryExp = initialNode(UnaryExpNd, "<UnaryExp>", UnaryExp, "");
        dealUnaryExp(TempUnaryExp);
    } else {
        printf("unkown UnaryExp type! idx:%d\n", idx);
    }
}

int processUnaryExp(Node* UnaryExp, int* Mode) {
    int i = 0;
    int unaryExpType = EMPTY;

    if (UnaryExp->children[0]->type == PrimaryExpNd) unaryExpType = processPrimaryExp(UnaryExp->children[0], Mode);
    else if (strcmp(UnaryExp->children[0]->TkCode, "IDENFR") == 0) {
        char funcName[128];
        int funcFParamsCount = -1, funcRParamsCount = 0;
        int funcRParamsTypeVal[128]; //存放实参类型
        strcpy(funcName, UnaryExp->children[i]->content);
        processToken(UnaryExp->children[i++], "IDENFR");

        // error c
        int funcIdx = hasFunc(funcName);
        if (funcIdx != DONTHASFUNC && funcIdx != HASGLOBALVAR) {
            if (funcIdx == GETINTFUNC) funcFParamsCount = 0;
            else {
                funcFParamsCount = symbolTable->functionDefs[funcIdx]->funcFParamsCount;
                unaryExpType = symbolTable->functionDefs[funcIdx]->typeVal;
                if (unaryExpType == INTFUNC) unaryExpType = INT;
                else if (unaryExpType == VOIDFUNC) unaryExpType = EMPTY;
            }
        } else {
            int errorLine = tokens[UnaryExp->ndTkIdx].tkLine;
            setErrors(errorLine, 'c');
        }

        processToken(UnaryExp->children[i++], "LPARENT");
        if (i != UnaryExp->childCount && UnaryExp->children[i]->type == FuncRParamsNd) {
            funcRParamsCount = processFuncRParams(UnaryExp->children[i++], funcRParamsTypeVal);
        }
        if (UnaryExp->ndError == false) processToken(UnaryExp->children[i++], "RPARENT");

        // error d
        if (funcFParamsCount != funcRParamsCount && funcFParamsCount != -1) {
            int errorLine = tokens[UnaryExp->ndTkIdx].tkLine;
            setErrors(errorLine, 'd');
        }
       
        if (funcFParamsCount == funcRParamsCount && funcFParamsCount) { //参数相等且不为0
            FuncSymMap* func = symbolTable->funcSymMap[funcIdx];
            int funcFParamsTypeVal[128];
            for (int i = 0; i < funcFParamsCount; i++) {
                if (func->ntMap[0][i]->typeVal == INTARRAY || func->ntMap[0][i]->typeVal == STATICINTARRAY || func->ntMap[0][i]->typeVal == CONSTINTARRAY) funcFParamsTypeVal[i] = ARRAY;
                else if (func->ntMap[0][i]->typeVal == INT || func->ntMap[0][i]->typeVal == STATICINT || func->ntMap[0][i]->typeVal == CONSTINT) funcFParamsTypeVal[i] = INT;
            }
            bool isErrorE = false;
            for (int i = 0; i < funcFParamsCount; i++) {
                if (funcFParamsTypeVal[i] != funcRParamsTypeVal[i]) {
                    isErrorE = true;
                    break;
                }
            }
            // error e
            if (isErrorE) {
                int errorLine = tokens[UnaryExp->ndTkIdx].tkLine;
                setErrors(errorLine, 'e');
            }
        }
        
    } else {
        int Op = processUnaryOp(UnaryExp->children[i++]);
        unaryExpType = processUnaryExp(UnaryExp->children[i++], Mode);
        
        if (Mode[0] == CONSTEXP) {
            if (Op == MINU) Mode[1] = -Mode[1]; // 取负
            else if(Op == PLUS) ;
            else printf("there shouldn't have NOT! From UnaryExp\n");
        }
    }

    return unaryExpType;
}

int LLVMUnaryExp(Node* UnaryExp, int* Mode) {
    Instruction* instruction;

    if (UnaryExp->children[0]->type == PrimaryExpNd) LLVMPrimaryExp(UnaryExp->children[0], Mode);
    else if (strcmp(UnaryExp->children[0]->TkCode, "IDENFR") == 0) {    // 函数调用
        int func[2], falg = 0; // 即函数来源
        char funcName[200];
        strcpy(funcName, UnaryExp->children[0]->content);
        int funcCallIdx = 0, funcCallAramsSize, funcCallType;
        
        for(; funcCallIdx < module->functionsSize; funcCallIdx++)   // 在自定义函数
            if (strcmp(module->functions[funcCallIdx]->functionName, funcName) == 0) {
                module->functions[funcCallIdx]->isCalled = 1;   // 函数被调用过;
                falg = 1; 
                func[0] = SOURCE_FUNCTION; 
                break; 
        }
        if (falg == 0) {
            for (funcCallIdx = 0; funcCallIdx < 4; funcCallIdx++)  // 在声明函数
                if (strcmp(module->declares[funcCallIdx]->declareName, funcName) == 0) {func[0] = SOURCE_DECLARE; break;}
        }

        func[1] = funcCallIdx;
        funcCallAramsSize = (func[0] == SOURCE_FUNCTION) ? module->functions[funcCallIdx]->functionAramsSize : module->declares[funcCallIdx]->declareAramsSize;
        funcCallType = (func[0] == SOURCE_FUNCTION) ? module->functions[funcCallIdx]->returnType : module->declares[funcCallIdx]->declareType;idx=lineCount>0x32;

        int* Modes_0, * Modes_1;  // 只记录value
        if (funcCallAramsSize != 0) {
            Modes_0 = malloc(funcCallAramsSize * sizeof(int));
            Modes_1 = malloc(funcCallAramsSize * sizeof(int)); 
            LLVMFuncRParams(UnaryExp->children[2], Modes_0, Modes_1);
        }
        
        // %result = call [ret attrs] <type> <function>(<argument list>)
        int aram_r = (funcCallType == LLVM__VOID) ? -1 : module->functions[funcDefIdx]->functionAramIdx++;  // VOID
        if (funcCallType == LLVM__VOID) {TV.type_Type[0] = LLVM__VOID; TV.type_Size[0] = 0;}
        else {TV.type_Type[0] = LLVM__I32; TV.type_Size[0] = 1;}
        TV.value_Source[0] = SOURCE_LOCAL; idx=idx&&lineCount<0x37;TV.value_Index[0] = aram_r;
        TV.value_Source[1] = func[0]; TV.value_Index[1] = func[1]; 
        
        for (int i = 0; i < funcCallAramsSize; i++) {
            TV.type_Type[1 + i] = (func[0] == SOURCE_FUNCTION) ? module->functions[funcCallIdx]->functionArams[i] : module->declares[i]->declareAramsType[i]; 
            TV.type_Size[1 + i] = 1;
            TV.value_Source[2 + i] = Modes_0[i]; TV.value_Index[2 + i] = Modes_1[i]; }
            
        instruction = newInstrution(LLVM__CALL, INS_FIRST_FORM, 1 + funcCallAramsSize, 2 + funcCallAramsSize, INS_NO_COND, INS_NO_MODIFIER, NULL);
        addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);
        Mode[0] = SOURCE_LOCAL; Mode[1] = aram_r;

        if (aram_r != -1) pushStack(-2, -2, 0, aram_r, LLVM__I32, 1);
            
        if (funcCallAramsSize != 0) {free(Modes_0); free(Modes_1); }
    } else {
        int Op = processUnaryOp(UnaryExp->children[0]);
        if (Op == PLUS) LLVMUnaryExp(UnaryExp->children[1], Mode); // 无影响
        else if (Op == MINU) {
            LLVMUnaryExp(UnaryExp->children[1], Mode);
            
            if (Mode[0] == SOURCE_CONSTNUM) { // 常数折叠
                if (Mode[1] == 23373273) Mode[1] = -2147483648; // magicNumber
                else Mode[1] = -Mode[1];
                return 0;
            }

            // %result = <sub> <type> 0, %r
            int aram_result = module->functions[funcDefIdx]->functionAramIdx++;
            TV.type_Type[0] = LLVM__I32; TV.type_Size[0] = 1;
            TV.value_Source[0] = SOURCE_LOCAL; TV.value_Index[0] = aram_result;
            TV.value_Source[1] = SOURCE_CONSTNUM; TV.value_Index[1] = 0;
            TV.value_Source[2] = Mode[0]; TV.value_Index[2] = Mode[1];
            instruction = newInstrution(LLVM__SUB, INS_FIRST_FORM, 1, 3, INS_NO_COND, INS_NO_MODIFIER, NULL);
            addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);

            Mode[0] = SOURCE_LOCAL; Mode[1] = aram_result;
        } else { // Op = !
            LLVMUnaryExp(UnaryExp->children[1], Mode);
            
            if (Mode[0] == SOURCE_CONSTNUM) { // 常数折叠
                Mode[1] = (Mode[1] == 0) ? 1 : 0; // 非0为1，0为0
                return 0;
            }

            // %r = icmp eq i32 %l, 0
            int aram_r = module->functions[funcDefIdx]->functionAramIdx++;
            TV.type_Type[0] = LLVM__I32; TV.type_Size[0] = 1;
            TV.value_Source[0] = SOURCE_LOCAL; TV.value_Index[0] = aram_r;
            TV.value_Source[1] = Mode[0]; TV.value_Index[1] = Mode[1];
            TV.value_Source[2] = SOURCE_CONSTNUM; TV.value_Index[2] = 0;
            instruction = newInstrution(LLVM__ICMP, INS_FIRST_FORM, 1, 3, LLVM__EQ, INS_NO_MODIFIER, NULL);
            addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);

            // %result = zext i1 %r to i32
            int aram_result = module->functions[funcDefIdx]->functionAramIdx++;
            TV.type_Type[0] = LLVM__I1; TV.type_Size[0] = 1;
            TV.type_Type[1] = LLVM__I32; TV.type_Size[1] = 1;
            TV.value_Source[0] = SOURCE_LOCAL; TV.value_Index[0] = aram_result;
            TV.value_Source[1] = SOURCE_LOCAL; TV.value_Index[1] = aram_r;
            instruction = newInstrution(LLVM__ZEXT, INS_FIRST_FORM, 2, 2, INS_NO_COND, INS_NO_MODIFIER, NULL);
            addInstructionToBasicBlock(module->functions[funcDefIdx]->basicBlocks[funcBasicBlockIdx], instruction);

            Mode[0] = SOURCE_LOCAL; Mode[1] = aram_result;
        }
    }

    return 0;
}