#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include"../global.h"

static char LLVM_TYPE_map[16][8] = {
    "i32" , // 0:LLVM__I32
    "i32*", // 1:LLVM__I32_PTR
    "i8",   // 2:LLVM__I8
    "i8*",  // 3:LLVM__I8_PTR
    "void", // 4:LLVM__VOID
    "i64",  // 5:LLVM__I64
    "i32[]",// 6:LLVM__I32_ARRAY
    "i8[]", // 7:LLVM__I8_ARRAY
    "i1"    // 8:LLVM__I1
};

static char LLVM_MODIFIER_map[8][32] = {
    "dso_local",                    // 0:LLVM__dso_local
    "dso_local constant",           // 1:LLVM__dso_local__constant
    "dso_local global",             // 2:LLVM__dso_local__global
    "internal global",              // 3:LLVM__internal__global
    "private unnamed_addr constant",// 4:LLVM__private__unnamed_addr__constant
    "inbounds"                      // 5:LLVM__inbounds
};

static char LLVM_INSTRUCTION_map[24][16] = {
    "add",
    "sub",
    "mul",
    "div",
    "rem",
    "icmp",
    "not",
    "or",
    "and",
    "call",
    "load",
    "store",
    "alloca",
    "getelementptr",
    "br",
    "ret",
    "label",
    "zext",
    "exp",
    "eqexp"
};

static char LLVM_COND_map[12][4] = {
    "eq",
    "ne",
    "ugt",
    "uge",
    "ult",
    "ule",
    "sgt",
    "sge",
    "slt",
    "sle"
};

#define MAXTEMPSTRSIZE 64

#define MAXDECLARESTRINGSIZE 64

char* declareToString(int declareIdx) {
    Declare* declare = module->declares[declareIdx];
    char* string = malloc(MAXDECLARESTRINGSIZE * sizeof(char));
    memset(string, 0, MAXDECLARESTRINGSIZE);
    strcpy(string, "declare ");
    strcat(string, LLVM_MODIFIER_map[declare->declareModifier]);
    strcat(string, " ");
    strcat(string, LLVM_TYPE_map[declare->declareType]);
    strcat(string, " @");
    strcat(string, declare->declareName);
    strcat(string, "(");
    for (int i = 0; i < declare->declareAramsSize; i++) {
        strcat(string, LLVM_TYPE_map[declare->declareAramsType[i]]);
        if (i != declare->declareAramsSize - 1) strcat(string, ", ");
    }
    strcat(string, ")");

    strcat(string, " #1");

    return string;
}


#define MAXSTRINGCONSTSTRINGSIZE 1024

char* stringConstToString(int stringConstIdx) {
    StringConst* stringConst = module->stringConsts[stringConstIdx];
    char* string = malloc(MAXSTRINGCONSTSTRINGSIZE * sizeof(char));
    memset(string, 0, MAXSTRINGCONSTSTRINGSIZE);
    char* tempStr = malloc(MAXTEMPSTRSIZE * sizeof(char)); 
    memset(tempStr, 0, MAXTEMPSTRSIZE);  
    strcpy(string, "@.str.");

    sprintf(tempStr, "%d", stringConst->stringNameCount);   //序号
    strcat(string, tempStr);

    strcat(string, " = ");
    strcat(string, LLVM_MODIFIER_map[stringConst->stringModifier - 1]); // 转化成 i8
    strcat(string, " [");
    
    sprintf(tempStr, "%d", stringConst->stringSize);   //序号
    strcat(string, tempStr);
    
    strcat(string, " x ");
    strcat(string, LLVM_TYPE_map[LLVM__I8]);
    strcat(string, "] c\"");

    strcat(string, strTrans(stringConst->string));

    strcat(string, "\"");

    free(tempStr);
    return string;
}

// 处理为输出的字符串(\n变\0A，末尾加\00)
char* strTrans(char* string) {
    int length = strlen(string);
    char* outString = malloc((length / 2 * 3 + 128) * sizeof(char)); // 全为\n的情况
    memset(outString, 0, length / 2 * 3 + 128);
    int outIdx = 0;
    for (int i = 0; i < length; i++) {
        if (i < length - 1 && string[i] == '\\' && string[i + 1] == 'n') {
            outString[outIdx++] = '\\';
            outString[outIdx++] = '0';
            outString[outIdx++] = 'A';
            i++;
        } else {
            outString[outIdx++] = string[i];
        }
    }
    strcat(outString, "\\00");
    return outString;
}


#define MAXGLOBALVARSTRINGSIZE 8192

char* globalVarToString(int globalVarIdx) {
    GlobalVar* globalVar = module->globalVars[globalVarIdx];
    char* string = malloc((64 + globalVar->valuesSize * 10) * sizeof(char));
    memset(string, 0, (64 + globalVar->valuesSize * 10));
    char* tempStr = malloc(MAXTEMPSTRSIZE * sizeof(char));
    memset(tempStr, 0, MAXTEMPSTRSIZE);
    strcpy(string, "@");
    strcat(string, globalVar->varName);
    strcat(string, " = ");
    strcat(string, LLVM_MODIFIER_map[globalVar->varModifier]);

    if (globalVar->varType == LLVM__I32) {
        strcat(string, " ");
        strcat(string, LLVM_TYPE_map[LLVM__I32]);
        strcat(string, " ");
        sprintf(tempStr, "%d", globalVar->values[0]);   //序号
        strcat(string, tempStr);
    } else if (globalVar->varType == LLVM__I32_ARRAY) {
        strcat(string, " [");
        sprintf(tempStr, "%d", globalVar->valuesSize);
        strcat(string, tempStr);
        strcat(string, " x ");
        strcat(string, LLVM_TYPE_map[LLVM__I32]);
        strcat(string, "]");
        if (globalVar->isAllzero) strcat(string, " zeroinitializer");
        else {
            strcat(string, " [");
            for (int i = 0; i < globalVar->valuesSize; i++) {
            strcat(string, LLVM_TYPE_map[LLVM__I32]);
            strcat(string, " ");
            sprintf(tempStr, "%d", globalVar->values[i]);
            strcat(string, tempStr);
            if (i != globalVar->valuesSize - 1) strcat(string, ", ");
            }
            strcat(string, "]");
        }
    } else {
        printf("wrong globalVar LLVM_TYPE! globalVarIdx:%d\n", globalVarIdx);
    }
    free(tempStr);
    return string;
}


#define MAXSTATICVARSTRINGSIZE 8192

char* staticVarToString(int staticVarIdx) {
    StaticVar* staticVar = module->staticVars[staticVarIdx];
    char* string = malloc((64 + staticVar->valuesSize * 10) * sizeof(char));
    memset(string, 0, (64 + staticVar->valuesSize * 10));
    char* tempStr = malloc(MAXTEMPSTRSIZE * sizeof(char));
    memset(tempStr, 0, MAXTEMPSTRSIZE);
    strcpy(string, "@");
    strcat(string, staticVar->varName);
    strcat(string, " = ");
    strcat(string, LLVM_MODIFIER_map[staticVar->varModifier]);

    if (staticVar->varType == LLVM__I32) {
        strcat(string, " ");
        strcat(string, LLVM_TYPE_map[LLVM__I32]);
        strcat(string, " ");
        sprintf(tempStr, "%d", staticVar->values[0]);
        strcat(string, tempStr);
    } else if (staticVar->varType == LLVM__I32_ARRAY) {
        strcat(string, " [");
        sprintf(tempStr, "%d", staticVar->valuesSize);
        strcat(string, tempStr);
        strcat(string, " x ");
        strcat(string, LLVM_TYPE_map[LLVM__I32]);
        strcat(string, "]");
        if (staticVar->isAllzero) strcat(string, " zeroinitializer");
        else {
            strcat(string, " [");
            for (int i = 0; i < staticVar->valuesSize; i++) {
                strcat(string, LLVM_TYPE_map[LLVM__I32]);
                strcat(string, " ");
                sprintf(tempStr, "%d", staticVar->values[i]);
                strcat(string, tempStr);
                if (i != staticVar->valuesSize - 1) strcat(string, ", ");
            }
            strcat(string, "]");
        }
    } else {
        printf("wrong globalVar LLVM_TYPE! globalVarIdx:%d\n", staticVarIdx);
    }
    free(tempStr);
    return string;
}


#define MAXFUNCTIONSTRINGSIZE 512   //之后要改

char* functionToString(int functionIdx) {
    Function* function = module->functions[functionIdx];
    char* string = malloc(MAXFUNCTIONSTRINGSIZE * sizeof(char));
    memset(string, 0, MAXFUNCTIONSTRINGSIZE);
    char* tempStr = malloc(MAXTEMPSTRSIZE * sizeof(char));
    memset(tempStr, 0, MAXTEMPSTRSIZE);
    strcpy(string, "define ");
    strcat(string, LLVM_MODIFIER_map[function->functionModifier]);
    strcat(string, " ");
    strcat(string, LLVM_TYPE_map[function->returnType]);
    strcat(string, " @");
    strcat(string, function->functionName);
    strcat(string, "(");
    for (int i = 0; i < function->functionAramsSize; i++) {
        strcat(string, LLVM_TYPE_map[function->functionArams[i]]);
        strcat(string, " %");
        sprintf(tempStr, "%d", i);
        strcat(string, tempStr);
        if (i != function->functionAramsSize - 1) strcat(string, ", ");
    }
    strcat(string, ")");
    strcat(string, " #0");
    free(tempStr);
    return string;
}


#define MAXINSTRUCTIONSTRINGSIZE 1024

char* instructionToString(Instruction* instruction) {
    char* string = malloc(MAXINSTRUCTIONSTRINGSIZE * sizeof(char));
    int opCode = instruction->opCode;
    if (opCode != LLVM__ICMP && opCode >= LLVM__ADD && opCode <= LLVM__AND) {
        char sign[2] = {'\0', '\0'};
        if (opCode == LLVM__DIV || opCode == LLVM__REM) strcpy(sign, "s");
        //icmp 特判
        sprintf(string, "%s = %s%s %s %s, %s", 
            valueToString(instruction, 0),
            sign,
            LLVM_INSTRUCTION_map[opCode],
            typeToString(instruction, 0),
            valueToString(instruction, 1),
            valueToString(instruction, 2));
        if (opCode == LLVM__NOT) { printf("there is no NOT instruction!\n"); }
    } else if (opCode == LLVM__ICMP) sprintf(string, "%s = icmp %s %s %s, %s",
            valueToString(instruction, 0),
            LLVM_COND_map[instruction->cond],
            typeToString(instruction, 0),
            valueToString(instruction, 1),
            valueToString(instruction, 2));
    else if (opCode == LLVM__CALL) {// 9：函数调用 %result = call [ret attrs] <type> <function>(<argument list>)
        char* aramsString = malloc(256 * sizeof(char));
        strcpy(aramsString, "");
        int aramsCount = -1;
        if (instruction->typesSize - 1 != instruction->valuesSize - 2) printf("ins call arams can't match!\n");
        else if (instruction->typesSize - 1 == 0) strcpy(aramsString, "");
        else {
            aramsCount = instruction->valuesSize - 2;
            char* temp = malloc(64 * sizeof(char));
            for (int i = 0; i < aramsCount; i++) {
                sprintf(temp, "%s %s", 
                    typeToString(instruction, 1 + i),
                    valueToString(instruction, 2 + i));
                
                strcat(aramsString, temp);
                if (i != aramsCount - 1) strcat(aramsString, ", ");
            }
            free(temp);
        }
        if (instruction->type_Type[0] == LLVM__VOID)  // VOID函数调用不需要输出
            sprintf(string, "call %s %s(%s)", 
                typeToString(instruction, 0),
                valueToString(instruction, 1),
                aramsString);
        else sprintf(string, "%s = call %s %s(%s)",
                valueToString(instruction, 0),
                typeToString(instruction, 0),
                valueToString(instruction, 1),
                aramsString);
    } else if (opCode == LLVM__LOAD) sprintf(string, "%s = load %s, %s* %s",
            valueToString(instruction, 0),
            typeToString(instruction, 0),
            typeToString(instruction, 1),
            valueToString(instruction, 1));

    else if (opCode == LLVM__STORE) sprintf(string, "store %s %s, %s* %s",
            typeToString(instruction, 0),
            valueToString(instruction, 0),
            typeToString(instruction, 1),
            valueToString(instruction, 1)); 

    else if (opCode == LLVM__ALLOCA) sprintf(string, "%s = alloca %s",
            valueToString(instruction, 0),
            typeToString(instruction, 0));

    else if (opCode == LLVM__GETELEMENTPTR) {
        if (instruction->typesSize == 3 && instruction->valuesSize == 3) 
            sprintf(string, "%s = getelementptr %s %s, %s* %s, %s %s",
                valueToString(instruction, 0),
                LLVM_MODIFIER_map[LLVM__inbounds],
                typeToString(instruction, 0),
                typeToString(instruction, 1),
                valueToString(instruction, 1),
                typeToString(instruction, 2),
                valueToString(instruction, 2));       
        else sprintf(string, "%s = getelementptr %s %s, %s* %s, %s %s, %s %s",
            valueToString(instruction, 0),
            LLVM_MODIFIER_map[LLVM__inbounds],
            typeToString(instruction, 0),
            typeToString(instruction, 1),
            valueToString(instruction, 1),
            typeToString(instruction, 2),
            valueToString(instruction, 2),
            typeToString(instruction, 3),
            valueToString(instruction, 3));
    }
    

    else if (opCode == LLVM__BR) {
        if (instruction->form == INS_FIRST_FORM) sprintf(string, "br i1 %s, label %%label%d, label %%label%d",
                valueToString(instruction, 0),
                instruction->value_Index[1],
                instruction->value_Index[2]);
        else sprintf(string, "br label %%label%d",
        instruction->value_Index[0]); }

    else if (opCode == LLVM__RET) {
        if (instruction->form == INS_FIRST_FORM) sprintf(string, "ret %s %s",
                typeToString(instruction, 0),
                valueToString(instruction, 0));
        else sprintf(string, "ret void"); }

    else if (opCode == LLVM__LABEL) sprintf(string, "label%d:", 
            instruction->value_Index[0]);

    else if (opCode == LLVM__ZEXT) sprintf(string, "%s = zext %s %s to %s", //%result = zext <type1> <value> to <type2>
            valueToString(instruction, 0),
            typeToString(instruction, 0),
            valueToString(instruction, 1),
            typeToString(instruction, 1));

    else if (opCode == LLVM__EXP || opCode == LLVM__EQEXP) sprintf(string, "%s = %s",
            valueToString(instruction, 0),
            LLVM_INSTRUCTION_map[opCode]);
    return string;
}

#define MAXVALUESTRINGSIZE 256
char* valueToString(Instruction* ins, int idx) {
    int value_0 = ins->value_Source[idx];
    int value_1 = ins->value_Index[idx];
    char* string = malloc(MAXVALUESTRINGSIZE * sizeof(char));
    if (value_0 == SOURCE_LOCAL) sprintf(string, "%%%d", value_1);
    else if (value_0 == SOURCE_CONSTNUM) sprintf(string, "%d", value_1);
    else if (value_0 == SOURCE_DECLARE) sprintf(string, "@%s", module->declares[value_1]->declareName);
    else if (value_0 == SOURCE_GLOBAL) sprintf(string, "@%s", module->globalVars[value_1]->varName);
    else if (value_0 == SOURCE_STATIC) sprintf(string, "@%s", module->staticVars[value_1]->varName);
    else if (value_0 == SOURCE_STRINGCONST) sprintf(string, "@.str.%d", module->stringConsts[value_1]->stringNameCount);
    else if (value_0 == SOURCE_FUNCTION) sprintf(string, "@%s", module->functions[value_1]->functionName);
    else printf("wrong value type:%d! can't trans to string, ins:%d, idx:%d!\n", value_0, ins->opCode, idx);
    return string;
}

#define MAXTYPESSTRINGSIZE 256
char* typeToString(Instruction* ins, int idx) {
    int type_0 = ins->type_Type[idx];
    int type_1 = ins->type_Size[idx];
    char* string = malloc(MAXTYPESSTRINGSIZE * sizeof(char));
    if (type_0 == LLVM__I32_ARRAY) sprintf(string, "[%d x %s]",
            type_1, LLVM_TYPE_map[LLVM__I32]);
    else if (type_0 == LLVM__I8_ARRAY) sprintf(string, "[%d x %s]",
            type_1, LLVM_TYPE_map[LLVM__I8]);
    else sprintf(string, "%s", LLVM_TYPE_map[type_0]);
    return string;
}

