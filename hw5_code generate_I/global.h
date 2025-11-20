#ifndef GLOBAL_H
#define GLOBAL_H

#include"Lexer/lexer.h"
#include"Parser/parser.h"
#include"Error/error.h"
#include"Symbol/symbol.h"
#include"Element/element.h"
#include"LLVM/llvm.h"

extern FILE *TESTFILE;

extern FILE* LEXER;
extern FILE* PARSER;
extern FILE* SYMBOL;
extern FILE* LLVM_IR;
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
    int type_Type[16];
    int type_Size[16];
    int value_Source[16];
    int value_Index[16];
};
extern struct INS_TV TV;

//error
extern bool isError;
extern Error* errors;
extern int errorCount;

#endif