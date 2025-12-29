#ifndef LLVM_H
#define LLVM_H

enum LLVM_TYPE {
    LLVM__I32,       // 0:i32
    LLVM__I32_PTR,   // 1:i32*
    LLVM__I8,        // 2:i8
    LLVM__I8_PTR,    // 3:i8*
    LLVM__VOID,      // 4:void

    LLVM__I64,       // 5:i64
    LLVM__I32_ARRAY, // 6:i32数组(用于和i32区分)
    LLVM__I8_ARRAY,  // 7:i8数组
    LLVM__I1         // 8:布尔型(用于cond)
};

enum LLVM_MODIFIER {    // 修饰符
    LLVM__dso_local,                        // 0：库函数声明，函数定义
    LLVM__dso_local__constant,              // 1：全局变量 const int
    LLVM__dso_local__global,                // 2：全局变量 int
    LLVM__internal__global,                 // 3：局部变量 static int
    LLVM__private__unnamed_addr__constant,  // 4：字符串常量
    LLVM__inbounds                          // 5：检查数组下标是否越界
};

enum LLVM_INSIDE_TYPE {     // INSIDE 的类型
    // 定义
    LLVM__CONSTDEF,             // 0：局部常量
    LLVM__STATICVARDEF,         // 1：局部静态变量
    LLVM__VARDEF,               // 2：局部一般变量
    // 条件
    LLVM__FOR_COND,             // 3：FOR判断条件
    LLVM__IF_COND,              // 4：IF判断条件
    // 跳转
    LLVM__BREAK_JR_NOCOND,      // 5：BREAK无条件跳转
    LLVM__CONTINUE_JR_NOCOND,   // 6：CONTINUE无条件跳转
    LLVM__FOR_JR_COND,          // 7：FOR条件跳转
    LLVM__FOR_JR_NOCOND,        // 8：FOR无条件跳转
    LLVM__IF_JR_COND,           // 9：IF条件跳转
    LLVM__IF_JR_NOCOND,         // 10：IF无条件跳转
    // 语句
    LLVM__FOR_STMT_1,           // 11：FOR第一条语句
    LLVM__FOR_STMT_2,           // 12：FOR第二条语句
    LLVM__EMPTYSTMT,            // 13：空语句(一般包含函数调用)
    LLVM__LVALSTMT,             // 14：左值表达式语句
    LLVM__PRINTFSTMT,           // 15：输出语句
    LLVM__RETURNSTMT,           // 16：返回语句

    LLVM__FUNCFPARAM           // 17：函数形参
};


enum LLVM_OPCODE {  // 指令集
    LLVM__ADD,              // 0：加                     %result = add <type> <value1>, <value2>
    LLVM__SUB,              // 1：减                     %result = sub <type> <value1>, <value2>
    LLVM__MUL,              // 2：乘                     %result = mul <type> <value1>, <value2>
    LLVM__DIV,              // 3：除                     %result = <s/u>div <type> <value1>, <value2> (有无符号)
    LLVM__REM,              // 4：取余                   %result = <s/u>rem <type> <value1>, <value2> (有无符号)
    LLVM__ICMP,             // 5：比较                   %result = icmp <cond> <type> <value1>, <value2>
    LLVM__CALL,             // 6：函数调用               %result = call [ret attrs] <type> <function>(<argument list>)
    LLVM__LOAD,             // 7：读内存                 %result = load <type>, <type>* <ptr>
    LLVM__STORE,            // 8：写内存                 store <type> <value>, <type>* <ptr>
    LLVM__ALLOCA,           // 9：分配内存               %result = alloca <type>
    LLVM__GETELEMENTPTR,    // 10：获取数组元素所在位置  %result = getelementptr [inbounds] <type>, <type>* <ptr>{, <type> <index>}*
    LLVM__BR,               // 11：(无)条件跳转          br i1 <cond>, label <iftrue>, label <iffalse> | br label <dest> 
    LLVM__RET,              // 12：退出函数(并返回值)    ret <type> <value> | ret void
    LLVM__LABEL,            // 13：用作标签              laber%value:
    LLVM__ZEXT,             // 14: 拓展类型              %result = zext <type1> <value> to <type2>
    LLVM__PHI,              // 15: PHI                   %result = phi <type> [ <value>, <label>]{, [ <value>, <label>]}
};

enum LLVM_COND { // icmp 指令 <cond> 参数
    LLVM__EQ,       // 0:eq：等于
    LLVM__NE,       // 1:ne：不等于
    LLVM__UGT,      // 2:ugt：无符号大于
    LLVM__UGE,      // 3:uge：无符号大于或等于
    LLVM__ULT,      // 4:ult：无符号小于
    LLVM__ULE,      // 5:ule：无符号小于或等于
    LLVM__SGT,      // 6:sgt：有符号大于
    LLVM__SGE,      // 7:sge：有符号大于或等于
    LLVM__SLT,      // 8:slt：有符号小于
    LLVM__SLE       // 9:sle：有符号小于或等于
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
    int isAllzero;
};


#define MAXSTATICVARNAMESIZE 128
typedef struct StaticVar StaticVar; // 静态变量(只记录在函数内定义的)
struct StaticVar {
    int varModifier;        // 修饰符 (internal global)
    //char funcName[MAXFUNCNAME];
    //int depth;          //层深
    char varName[MAXSTATICVARNAMESIZE]; 
    int varType;
    int valuesSize;
    int* values;
    int isAllzero;
};


#define SOURCE_GLOBAL 1         // 全局变量
#define SOURCE_STATIC 2         // 静态变量
#define SOURCE_LOCAL 3          // 局部变量
#define SOURCE_CONSTNUM 4       // 常量
#define SOURCE_DECLARE 5        // 库函数声明
#define SOURCE_STRINGCONST 6    // 字符串
#define SOURCE_FUNCTION 7       // 自定义函数
#define SOURCE_LABEL 8          // 标签

#define INS_FIRST_FORM 1    // 常规形式
#define INS_SECOND_FORM 2   // 第二形式
#define INS_NO_COND -1      // 没有条件
#define INS_NO_MODIFIER -1  // 无修饰符
#define INS_IS_NOT_LABEL -2 // 不是标签(用于基本块的第一条指令)
#define INS_IS_LABEL -3     // 是标签
typedef struct Instruction Instruction; // 指令
struct Instruction {
    int opCode;             // 指令类型
    int form;               // 对应该指令的哪种形式
    int type_Type[128];      // 对应<type>
    int type_Size[128];
    int typesSize;          // <type> 数量
    int value_Source[128];   // 对应<value>
    int value_Index[128];
    int valuesSize;         // <value> 数量
    int cond;               // 对应icmp中的<cond>
    int modifier;           // 指令修饰符
    // 可扩展字段
    char extra[32];     
};


#define NO_JR 0     //不是跳转
#define COND_JR 1   //条件跳转
#define NOCOND_JR 2 //无条件跳转
#define NO_LABEL -1
#define MAXINSIDECONTENTSIZE 64
typedef struct FuncInside FuncInside;
struct FuncInside {
    int index; //第几条
    Node* node;
    int isJR;
    // 默认第一条为真标签，第二条为假标签
    int label; //跳转到的index
    int label2; // 用于条件跳转
    int isEntry;    // 是否为入口语句
    char content[MAXINSIDECONTENTSIZE]; //存输出字符
    int typeVal;

    // 中端优化
    int loopType;       //  该Inside所在的块处在循环的什么位置
};
#define NOT_LOOP 0
#define LOOP_HEAD 1
#define LOOP_TAIL 2


#define BASIC_BLOCK_NO_LABEL -1
typedef struct BasicBlock BasicBlock; // 基本块
struct BasicBlock {
    int startIdx;               // 基本块的入口下标
    int endIdx;                 // 基本块的结束下标
    int nextBlock[2];           // 出度最多为 2， 指向流向的基本块下标
    // startIdx <= Idx <= endIdx
    Instruction** instructions; // 基本块内指令
    int instructionsSize;
    int instructionsCapacity;
    Instruction* labelInstruction; // 基本块标签指令

    int isInLoop;
};


#define LEVEL_BEGING -1 //用于层级开始时的变量序号
typedef struct VarsStackElement VarsStackElement;   // 变量栈内元素
struct VarsStackElement {
    int varNum;     // 变量序号
    // ntMap 内坐标
    int ntMapI;
    int ntMapJ;
    int type;       // 静态变量(1) 局部变量(0)

    int Type_type;
    int Type_size;
};


#define MAXVARSSTACKSIZE 2048
#define MAXFUNCTIONLEVELSIZE 1024
typedef struct VarsStack VarsStack; // 变量栈 (处理函数局部变量)(全部函数用一个)
struct VarsStack {
    VarsStackElement** stack;
    int* levelIndexStack;     // 记录当前函数的所有层级(IN)开始下标(方便之后离开层级时退栈)
    int levelIndexHead;
    int head;   // 栈顶
};


typedef struct Function Function; // 函数体
struct Function {
    int functionModifier;       // 修饰符(dso_local)
    int returnType;             // 返回类型
    char functionName[MAXFUNCNAME];
    int functionAramsSize;      // 参数个数
    int* functionArams;         // 存参数类型

    int functionAramIdx;        // 参数索引，当前最新的参数的下标
    int functionLabelIdx;       // 标签索引，和参数索引分开

    FuncInside** insides;
    int insidesSize;
    int insidesCapacity;

    BasicBlock** basicBlocks;   // 函数基本块
    int basicBlocksSize; 
    int basicBlocksCapacity;

    //第一维为inside下标，第二维为种类(LEVEL_IN, LEVEL_OUT)
    int** functionLevelQueue;    // 记录所有进入和离开作用域的inside下标的队列(先进先出)
    int functionLevelQueueBegin; // 队头坐标
    int functionLevelQueueEnd;   // 队尾坐标

    int isCalled;                // 是否被调用过
};
#define STACK_LEVEL_IN 1
#define STACK_LEVEL_OUT 2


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

    VarsStack* varStack;
};




// llvm.c
void LLVM();
void fprintfLLVM();
void fprintfLLVMNotInstructions(FILE* OUTPUT);
void fprintfInsides(int funcIdx);
void fprintfLevelQueue(int funcDefIdx);
void fprintfInstructions(int funcIdx);
void freeLLVM();
void freeFunctions();
void freeBasicBlock(Function* function);
void freeFunctionInsides(Function* function);


// llvmTools.c
void initialModule();
void initialDeclares();
Declare* newDeclare(int DeclareType, char* DeclareName, int DeclareAramsSize, int* DeclareAramsType);
void addStringConst(char* String);
void initialGlobalVars();
void addStaticVar(int FuncDefIdx, int ntMapI, int ntMapJ);
void initialFunctions();
BasicBlock* addBasicBlock(int FuncIdx, int startIdx, int endIdx);
FuncInside* addFuncInside(Node* node, int isJR, int label, char* content, int typeVal);
void addOKFuncInside(FuncInside* inside);
void addFuncInsideLabel(FuncInside* inside, int label);

void LLVMBasicBlock();
void getBasicBlockEntry();
void getBasicBlocks();
void getBasicBlocksNextBlocks();
void initialVarsStack();
VarsStackElement* newVarsStackElement(int ntMapI, int ntMapJ, int varNum, int type, int Type_type, int Type_size);
void pushStack(int ntMapI, int ntMapJ, int type, int varNum, int Type_type, int Type_size);
void popStack();
void addInstructionToBasicBlock(BasicBlock* basicBlock, Instruction* instruction);
Instruction* newInstrution(int opCode, int form, int typesSize, int valuesSize, int cond, int modifier, char* extra);
Instruction* copyInstrution(Instruction* ins);


//llvmGenerate.c
void LLVMGenerate();
void dealInside(int insideIdx);
void InsideToInstruction(int insideIdx);
void dealDefineInside(FuncInside* inside);
void dealFUNCFPARAM(int insideIdx);
void dealCondInside(FuncInside* COND_inside, FuncInside* JR_COND_inside);
void dealNoCondJumpInside(FuncInside* inside);
void dealStmtInside(FuncInside* inside);
void dealLValStmtInside(Node* LVal, Node* Exp);
int getInitValExpCount(Node* InitVal);
int getLValStmtCount(Node* ForStmt);
int getPrintfStmtExpCount(Node* PrintfStmt);
int getBasicBlockLabelNum(int blockIdx);
char* splitStr(char **pstr);
int findTTandTSbyVSandVI(int* T, int* V);



//toSting.c
char* declareToString(int declareIdx);
char* stringConstToString(int stringConstIdx);
char* strTrans(char* string);
char* globalVarToString(int globalVarIdx);
char* staticVarToString(int staticVarIdx);
char* functionToString(int functionIdx);
char* instructionToString(Instruction* instruction);
char* valueToString(Instruction* ins, int idx);
char* typeToString(Instruction* ins, int idx);

#endif