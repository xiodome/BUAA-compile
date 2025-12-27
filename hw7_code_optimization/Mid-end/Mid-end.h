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
typedef struct CFGBasicBlock CFGBasicBlock;
struct CFGBasicBlock { // CFG 中的基本块节点
    int id; // 基本块对应的id(实际上就是下标)
    
    int* doms; // 基本块的支配块
    int domsSize;
};

typedef struct CFG CFG;
struct CFG { // 记录每个 function 的 CFG
    CFGBasicBlock** CFGBasicBlocks;
    int** preds;    // 每个基本块的前驱块
    int* predsColSize;  
    int** succs;  // 每个基本块的后继块
    int* succsColSize; // 0 或 1 或 2

    int CFGsize; // 实际上就是基本块数量
};






typedef struct MidEndMoudle MidEndMoudle;
struct MidEndMoudle {  // 中端模块结构体
    MidEndFunction** midEndFunctions;  // 函数
    CFG** CFGs; // 函数对应的 CFG

    int midEndFunctionsSize;
};

// Mid-end.c
void LLVMOptimization(int optimizationLevel);
void fprintfLLVMOptimization();
void freeMidEnd(int optimizationLevel);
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
void getDoms();
void freeCFGs();
void fprintfCFGs();


#endif