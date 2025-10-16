#ifndef LEXER_H
#define LEXER_H

#include<stdbool.h>

enum classesCode {
    IDENFR,     // 0   Ident
    INTCON,     // 1   IntConst
    STRCON,     // 2   StringConst
    CONSTTK,    // 3   const    (1)
    INTTK,      // 4   int      (2)
    STATICTK,   // 5   static   (3)
    BREAKTK,    // 6   break    (4)
    CONTINUETK, // 7   continue (5)
    IFTK,       // 8   if       (6)
    MAINTK,     // 9   main     (7)
    ELSETK,     // 10  else     (8)
    NOT,        // 11  !
    AND,        // 12  &&
    OR,         // 13  ||
    FORTK,      // 14  for      (9)
    RETURNTK,   // 15  return   (10)
    VOIDTK,     // 16  void     (11)
    PLUS,       // 17  +
    MINU,       // 18  -
    PRINTFTK,   // 19  printf   (12)
    MULT,       // 20  *
    DIV,        // 21  /
    MOD,        // 22  %
    LSS,        // 23  <
    LEQ,        // 24  <=
    GRE,        // 25  >
    GEQ,        // 26  >=
    EQL,        // 27  ==
    NEQ,        // 28  !=
    SEMICN,     // 29  ;
    COMMA,      // 30  ,
    LPARENT,    // 31  (
    RPARENT,    // 32  )
    LBRACK,     // 33  [
    RBRACK,     // 34  ]
    LBRACE,     // 35  {
    RBRACE,     // 36  }
    ASSIGN      // 37  =
};

#define MAXTOKENCOUNT 1000000
#define MAXTOKENSIZE 200 
#define MAXTOKENCODESIZE 20

typedef struct token token;
struct token {
    int  tkCode;
    char code[MAXTOKENCODESIZE];
    char tkName[MAXTOKENSIZE];
    int  tkLine;
};

#define MAXTOKENTYPE 36
#define CONIDENTEND 12
#define DOUBLEEND 18
#define MAXCONIDENTSIZE 15

typedef struct Buf Buf;
struct Buf {
    char buf[MAXTOKENSIZE];
    bool hasDigit;
};

#define NO_COMMENT 0    //当前不在注释状态
#define BLOCK_COMMENT 1 //多行注释： /* */
#define LINE_COMMENT 2  //单行注释   //


//lexer.c
char newGetc();
void fprintfLexer();
void loop();
void freeLexer();
void Lexer();

//skip.c
void setToken(int TkCoke, char* Code, char* TkName);
Buf* initialBuf();
void dealComment();
void dealIdent(char* buf);

void skipSpace();
void skipComment(int commentType);
void skipStringConst();
void skipIntConst();
void skipIdent();
void skipSymbol();

#endif