#ifndef GLOBAL_H
#define GLOBAL_H

#include"Lexer/lexer.h"
#include"Parser/parser.h"
#include"Error/error.h"
#include"Symbol/symbol.h"
#include"LLVM/llvm.h"
#include"Mid-end/Mid-end.h"
#include"MIPS/mips.h"
#include"Back-end/Back-end.h"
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
extern char ch;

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
extern AnalysisMoudle* analysisMoudle;

//Back-end


//error
extern bool isError;
extern Error* errors;
extern int errorCount;


// compiler.c
extern int optimizationLevel_midend;
extern int optimizationLevel_backend;

#endif