#ifndef GLOBAL_H
#define GLOBAL_H

#include"Lexer/lexer.h"
#include"Parser/parser.h"
#include"Error/error.h"

extern FILE *TESTFILE;

extern FILE* LEXER;
extern FILE* PARSER;
extern FILE* ERROR;

//Lexer
extern token* tokens;
extern int tokenCount;
extern int lineCount;
extern char ch;

//Parser
extern Node* CompUnit;
extern int idx;

//error
extern bool isError;
extern Error* errors;
extern int errorCount;

#endif