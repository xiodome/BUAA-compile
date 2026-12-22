#ifndef GLOBAL_H
#define GLOBAL_H

#include "driver.h"

#include"Lexer/lexer.h"
#include"Parser/parser.h"
#include"Error/error.h"
#include"Symbol/symbol.h"
#include"LLVM/llvm.h"
#include"Mid-end/Mid-end.h"
#include"MIPS/mips.h"
#include"Element/element.h"

extern FILE *TESTFILE;

extern FILE* LEXER;
extern FILE* PARSER;
extern FILE* SYMBOL;
extern FILE* LLVM_IR;
extern FILE* MID_END;
extern FILE* MIPS;
extern FILE* ERROR;

//Lexer
extern token* tokens;
extern int tokenCount;
extern int lineCount;
extern int ch;

//Parser
extern Node* CompUnit;
extern int idx;

//Symbol
extern bool isInVoidFunc;
extern int loopDepth;
extern SymbolTable* symbolTable;

//LLVM
extern Module* module;
extern int funcDefIdx;
extern int funcBasicBlockIdx;
extern int funcDepth;

struct INS_TV {
    int type_Type[128];
    int type_Size[128];
    int value_Source[128];
    int value_Index[128];
};
extern struct INS_TV TV;

//MID-END
extern MidEndMoudle* midEndModule;
extern int CFGIdx;
extern int newVal;


//MIPS
extern MIPSMoudle* mipsMoudle;
extern int mipsFuncIdx;
extern int mipsBlockIdx;


//Back-end


//error
extern bool isError;
extern Error* errors;
extern int errorCount;


// compiler.c
extern int optimizationLevel_midend;
extern int optimizationLevel_backend;
extern int enableGVN;
extern int enableBackendCleanup;
extern int dumpLiveness;
extern int dumpGraphColor;
extern int useGraphRegalloc;

typedef struct IRMetrics {
    unsigned long long instructions, loads, stores, allocas, phis, arithmetic;
} IRMetrics;

typedef struct CompilerMetrics {
    IRMetrics irBefore, irAfter;
    unsigned long long registerEvictions, spillStores, spillReloads, allocatorStackLoads;
    unsigned long long elidedCallSaves, elidedCallRestores, elidedFallthroughJumps;
    unsigned long long graphSpilledValues, graphColoredValues;
    unsigned long long graphCalleeSaveStores, graphCalleeSaveRestores;
    unsigned long long graphPhiStores, graphPhiLoads;
} CompilerMetrics;

extern CompilerMetrics compilerMetrics;

#endif
