#ifndef MID_END_H
#define MID_END_H

#include"../LLVM/llvm.h"

#define OPTIMIZATION_LEVEL_NONE 0
#define OPTIMIZATION_LEVEL_BASIC 1 
#define OPTIMIZATION_LEVEL_AGGRESSIVE 2

/* =============================================== LEVEL_NONE =============================================== */
typedef struct MidEndBasicBlock MidEndBasicBlock;
struct MidEndBasicBlock {   // 中端优化使用到的基本块结构体
    int labelNum;

    Instruction** instructions;
    int instructionsSize;
    int instructionsCapacity;

    int nextBlockIdxs[2];
    int* lastBlockIdxs;
    int lastBlockSize;

    int isInLoop;   // 是否在循环中
};


typedef struct MidEndFunction MidEndFunction;
struct MidEndFunction {
    int returnType;             // 返回类型
    char functionName[128];
    int functionAramsSize;      // 参数个数
    int* functionArams;         // 存参数类型

    MidEndBasicBlock** mergedBasicBlocks;
    int mergedBasicBlocksSize;
    int mergedBasicBlocksCapacity;

    int llvmFuncIdx;            // 对应未优化前的函数下标
};



/* =============================================== LEVEL_BASIC =============================================== */
typedef struct phiIns phiIns;
struct phiIns { // %result = phi %type [%val, %label] , ....
    int varNum;
    int varType;
    int dst;
    int* predVals;
    int* predValsSource;
    int* predLabels;
    int* predBlockIdxs;
    int predsSize;
};

typedef struct CFGVar CFGVar;
struct CFGVar {
    int VarNum;
    int VarType;
    int* DefBlocks; // 定义了变量的基本块： W
    int DefBlocksSize;   

    int* PhiBlocks; // 应该插入 phi 的基本块： F
    int PhiBlocksSize;
};


typedef struct CFGBasicBlock CFGBasicBlock;
struct CFGBasicBlock { // CFG 中的基本块节点
    int id; // 基本块对应的id(实际上就是下标)
    int reachable;  // 基本块是否可达
    
    int* doms; // 基本块的支配块
    int domsSize;

    int immDom; // 直接支配块

    // 用于支配树
    int* DomTreeChildren;    
    int DomTreeChildCount;

    int* DF;    // 支配边界
    int DFSize; // 支配边界数量

    // 该基本块中的定义
    int* Defs;
    int DefsSize;

    // 要插入的 phi 指令
    phiIns** phiInses;
    int phiInsSize; 

    // mem2reg 后基本块中的指令
    Instruction** instructions;
    int instructionsSize;
};

typedef struct CFG CFG;
struct CFG { // 记录每个 function 的 CFG
    CFGBasicBlock** CFGBasicBlocks;
    int** preds;    // 每个基本块的前驱块
    int* predsColSize;  
    int** succs;  // 每个基本块的后继块
    int* succsColSize; // 0 或 1 或 2

    // 该函数中的定义
    CFGVar** vars;
    int varsSize;

    int CFGsize; // 实际上就是基本块数量
};

#define UNDEFVAL -1


typedef struct ExprKey ExprKey;
struct ExprKey {    // 用于GVN
    int opCode;  // 只处理 ADD SUB MUL DIV REM ICMP ZEXT GETELEMENTPTR
    int icmpCond;    // ICMP 的比较类型
    // zext 只有一个操作数，其余均为两个
    int resIndex; 
    int resSource;
    int op0Index;
    int op0Source;
    int op1Index;
    int op1Source;
    int op2Index;
    int op2Source;
};

typedef struct KeyMap KeyMap;
struct KeyMap { // 用于常量折叠
    int value;
    int source; 
};



typedef struct MidEndMoudle MidEndMoudle;
struct MidEndMoudle {  // 中端模块结构体
    MidEndFunction** midEndFunctions;  // 函数
    CFG** CFGs; // 函数对应的 CFG

    int midEndFunctionsSize;
};

// Mid-end.c
void LLVMOptimization(int optimizationLevel_midend);
void fprintfLLVMOptimization();
void freeMidEnd(int optimizationLevel_midend);
void fprintfIsInLoop();

// LLVMOptimize_NONE.c
void initialMidEndModule();
void initialMidEndFunctions();
MidEndBasicBlock** initialMergedBasicBlocks(int funcIdx, int* mergedBasicBlocksSize, int* mergedBasicBlocksCapacity);
MidEndBasicBlock** getDivisedBasicBlocks(int funcIdx, int* divisedBasicBlocksSize, int* divisedBasicBlocksCapacity);
MidEndBasicBlock** getMergedBasicBlocks(MidEndBasicBlock** divisedBasicBlocks, int divisedBasicBlocksSize, int* mergedBasicBlocksSize, int* mergedBasicBlocksCapacity);
void getBasicBlocksNeighbors(MidEndBasicBlock** basicBlocks, int basicBlocksSize);
void addInstructionToMidEndBasicBlock(MidEndBasicBlock* midEndBasicBlock, Instruction* instruction);
void freeMergedBlocks();

// LLVMOptimize_BASIC.c
void initialCFGs();
void dfsReachable(int CFGIdx, int BlockId);
void getDoms();
void getImmDoms();
void getDomTree();
void getDF();
void getVarsAndDefs();
void getPhis();
void InsertPhiIns();
void mem2regRename();
void renameBlock(int blockIdx, int** originVals);
void GVN();
void GVNBlock(int blockIdx, ExprKey** exprKeys, int keySize, KeyMap** KeyMaps);
void eliminatePhi();

// LLVMOptimizeTools.c
void flushInstructionVirtRegs();
void freeCFGs();
void fprintfCFGs();
void fprintfMem2regInses();
char* phiToString(phiIns* ins);
void exchangeMergedBasicBlock();
ExprKey* newExprKey(int opCode, int icmpCond, int rI, int rS, int o0I, int o0S, int o1I, int o1S, int o2I, int o2S);
ExprKey* copyExprKeys(ExprKey* origin);
int findKey(ExprKey** exprKeys, int keysSize, ExprKey* key, int* result);
void fprintfBrWithPhi(FILE* MEM2REG, Instruction* ins);

#endif