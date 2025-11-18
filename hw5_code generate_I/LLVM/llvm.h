#ifndef LLVM_H
#define LLVM_H

enum LLVM_TYPE {
    LLVM__I32,       // 0:i32
    LLVM__I32_PTR,   // 1:i32*
    LLVM__I8,        // 2:i8
    LLVM__I8_PTR,    // 3:i8*
    LLVM__VOID       // 4:void
};

enum LLVM_MODIFIER {    // 修饰符
    LLVM__dso_local,                        // 0：库函数声明，函数定义
    LLVM__dso_local__constant,              // 1：全局变量 const int
    LLVM__dso_local__global,                // 2：全局变量 int
    LLVM__internal__global,                 // 3：全局/局部变量 static int
    LLVM__private__unnamed_addr__constant   // 4：字符串常量
};



#define MAXDECLARENAMESIZE 128
// declare modifier type @name(arams)
typedef struct Declare Declare; // 库函数声明
struct Declare {
    int declareModifier;                    // 修饰符
    int declareType;                        // 类型
    char declareName[MAXDECLARENAMESIZE];   // 名字
    int declareAramsSize;                   // 参数个数
    int* declareAramsType;                  // 参数类型
};


typedef struct StringConst StringConst; // 字符串(printf用)
struct StringConst {
    int stringModifier;     // 修饰符 (private unnamed_addr constant)
    int stringNameCount;    // 字符串均为 (str.count)
    int stringType;
    int stringSize;
    char* string;
};


#define MAXGLOBALVARNAMESIZE 128
typedef struct GlobalVar GlobalVar; // 全局变量(全局定义的静态变量也在这)
struct GlobalVar {
    int varModifier;        // 修饰符 (dso_local constant|dso_local global|internal global)
    char varName[MAXGLOBALVARNAMESIZE];
    int varType;
    int valuesSize;
    int* values;
};


#define MAXSTATICVARNAMESIZE 128
typedef struct StaticVar StaticVar; // 静态变量(只记录在函数内定义的)
struct StaticVar {
    int varModifier;        // 修饰符 (internal global)
    char funcName[MAXFUNCNAME];
    char varName[MAXSTATICVARNAMESIZE];
    int depth;          //层深
    int varType;
    int valuesSize;
    int* values;
};


typedef struct Instruction Instruction; // 指令
struct Instruction {

};


#define NO_JR 0     //不是跳转
#define COND_JR 1   //条件跳转
#define NOCOND_JR 2 //无条件跳转
#define NO_LABEL -1
#define MAXINSIDECONTENTSIZE 32
typedef struct FuncInside FuncInside;
struct FuncInside {
    int index; //第几条
    Node* node;
    int isJR;
    int label; //跳转到的index
    char content[MAXINSIDECONTENTSIZE]; //存输出字符
    int isEntry;    // 是否为入口语句
};


typedef struct BasicBlock BasicBlock; // 基本块
struct BasicBlock {
    int startIdx;               // 基本块的入口下标
    int endIdx;                 // 基本块的结束下标
    int nextBlock[2];           // 出度最多为 2， 指向流向的基本块下标
    // startIdx <= Idx <= endIdx
    Instruction** instructions; // 基本块内指令
    int instructionsSize;
    int instructionsCapacity;
};


typedef struct Function Function; // 函数体
struct Function {
    int functionModifier;       // 修饰符(dso_local)
    int returnType;             // 返回类型
    char functionName[MAXFUNCNAME];
    int functionAramsSize;      // 参数个数
    int* functionArams;

    int functionAramIdx;        // 参数索引，当前最新的参数的下标

    FuncInside** insides;
    int insidesSize;
    int insidesCapacity;

    BasicBlock** basicBlocks;   // 函数基本块
    int basicBlocksSize; 
    int basicBlocksCapacity;
};


typedef struct Module Module;
struct Module {
    int declaresSize;
    Declare** declares;

    int stringConstsSize;
    StringConst** stringConsts;

    int globalVarsSize;
    GlobalVar** globalVars;

    int staticVarsSize;
    StaticVar** staticVars;

    int functionsSize;
    Function** functions;
};




// llvm.c
void LLVM();
void fprintfLLVM();
void fprintfInsides(int funcIdx);
void freeLLVM();
void freeFunctions();
void freeBasicBlock(Function* function);
void freeFunctionInsides(Function* function);


// llvmTools.c
void initialModule();
void initialDeclares();
Declare* newDeclare(int DeclareType, char* DeclareName, int DeclareAramsSize, int* DeclareAramsType);
void addStringConst(int StringSize, char* String);
void initialGlobalVars();
void addStaticVar(int FuncDefIdx, int ntMapI, int ntMapJ);
void initialFunctions();
BasicBlock* addBasicBlock(int FuncIdx, int startIdx, int endIdx);
FuncInside* addFuncInside(Node* node, int isJR, int label, char* content);
void addFuncInsideLabel(FuncInside* inside, int label);
void getBasicBlockEntry();
void getBasicBlocks();
void getBasicBlocksNextBlocks();


//toSting.c
char* declareToString(int declareIdx);
char* stringConstToString(int stringConstIdx);
char* strTrans(char* string);
char* globalVarToString(int globalVarIdx);
char* staticVarToString(int staticVarIdx);
char* functionToString(int functionIdx);

#endif