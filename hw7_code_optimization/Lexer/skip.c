#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<ctype.h>

#include"../global.h"

token tokenMap[MAXTOKENTYPE] = {
    //const ident
    {3, "CONSTTK", "const"},  //0
    {4, "INTTK", "int"},
    {5, "STATICTK","static"},
    {6, "BREAKTK", "break"},
    {7, "CONTINUETK", "continue"},
    {8, "IFTK", "if"},
    {9, "MAINTK", "main"},
    {10, "ELSETK", "else"},
    {14, "FORTK", "for"},
    {15, "RETURNTK", "return"},
    {16, "VOIDTK", "void"},
    {19, "PRINTFTK", "printf"},
    //symbol
    //double
    {12, "AND", "&&"},  //12
    {13, "OR", "||"},
    {24, "LEQ", "<="},
    {26, "GEQ", ">="},
    {27, "EQL", "=="},
    {28, "NEQ", "!="},
    //single
    {11, "NOT", "!"},  //18
    {17, "PLUS", "+"},
    {18, "MINU", "-"},
    {20, "MULT", "*"},
    {21, "DIV", "/"},
    {22, "MOD", "%"},
    {23, "LSS", "<"},    
    {25, "GRE", ">"},
    {29, "SEMICN", ";"},
    {30, "COMMA", ","},
    {31, "LPARENT", "("},
    {32, "RPARENT", ")"},
    {33, "LBRACK", "["},
    {34, "RBRACK", "]"},
    {35, "LBRACE", "{"},
    {36, "RBRACE", "}"},
    {37, "ASSIGN", "="}
};

int nowLine = -1;
int tokenCapacity = 0;

void setToken(int TkCodeVal, char* TkCode, char* TkName) {
    if (tokenCount >= MAXTOKENCOUNT && TkCodeVal != -1)
        sourceError(nowLine, "too many tokens");
    if (tokenCount >= tokenCapacity) {
        int capacity = tokenCapacity == 0 ? 8 : tokenCapacity * 2;
        token *grown = realloc(tokens, (size_t)capacity * sizeof(token));
        if (!grown) {
            fprintf(stderr, "compiler: token allocation failed\n");
            exit(COMPILE_IO_ERROR);
        }
        tokens = grown;
        tokenCapacity = capacity;
    }
    tokens[tokenCount].tkCodeVal = TkCodeVal;
    strcpy(tokens[tokenCount].tkCode, TkCode);
    strcpy(tokens[tokenCount].tkName, TkName);
    tokens[tokenCount].tkLine = nowLine;
    tokenCount++;
}

static void appendChar(char *buf, size_t *index, int character) {
    if (*index >= MAXTOKENSIZE - 1)
        sourceError(nowLine, "token too long");
    buf[(*index)++] = (char) character;
    buf[*index] = '\0';
}

void dealIdent(char *buf) {
    for (int i = 0; i < CONIDENTEND; i++) {
        if (strcmp(buf, tokenMap[i].tkName) == 0) {
            setToken(tokenMap[i].tkCodeVal, tokenMap[i].tkCode, buf);
            return;
        }
    }
    setToken(IDENFR, "IDENFR", buf);
}

void skipSpace() {
    while (isspace(ch)) ch = newGetc();
}

void skipComment(int commentType) {
    if (commentType == LINE_COMMENT) {
        while (ch != '\n' && ch != EOF) ch = newGetc();
        if (ch != EOF) ch = newGetc();
    } else if (commentType == BLOCK_COMMENT) {
        int last = 0;
        while ((ch = newGetc()) != EOF) {
            if (last == '*' && ch == '/') {
                ch = newGetc();
                return;
            }
            last = ch;
        }
        sourceError(nowLine, "unterminated block comment");
    }
}

void dealComment() {
    nowLine = lineCount;
    ch = newGetc();
    if (ch == '/') skipComment(LINE_COMMENT);
    else if (ch == '*') skipComment(BLOCK_COMMENT);
    else setToken(DIV, "DIV", "/");
}

void skipStringConst() {
    char buf[MAXTOKENSIZE] = {0};
    size_t index = 0;
    nowLine = lineCount;
    appendChar(buf, &index, ch);
    while ((ch = newGetc()) != '"') {
        if (ch == EOF || ch == '\n') sourceError(nowLine, "unterminated string");
        appendChar(buf, &index, ch);
    }
    appendChar(buf, &index, ch);
    setToken(STRCON, "STRCON", buf);
    ch = newGetc();
}

void skipIntConst() {
    char buf[MAXTOKENSIZE] = {0};
    size_t index = 0;
    nowLine = lineCount;
    do {
        appendChar(buf, &index, ch);
        ch = newGetc();
    } while (isdigit(ch));
    if (buf[0] == '0' && index > 1) sourceError(nowLine, "integer constant has leading zero");
    setToken(INTCON, "INTCON", buf);
}

void skipIdent() {
    char buf[MAXTOKENSIZE] = {0};
    size_t index = 0;
    nowLine = lineCount;
    do {
        appendChar(buf, &index, ch);
        ch = newGetc();
    } while (isdigit(ch) || isalpha(ch) || ch == '_');
    dealIdent(buf);
}

void skipSymbol() {
    nowLine = lineCount;
    int previous = ch;
    ch = newGetc();
    if (ch != EOF) {
        char pair[3] = {(char)previous, (char)ch, '\0'};
        for (int i = CONIDENTEND; i < DOUBLEEND; i++) {
            if (strcmp(pair, tokenMap[i].tkName) == 0) {
                setToken(tokenMap[i].tkCodeVal, tokenMap[i].tkCode, pair);
                ch = newGetc();
                return;
            }
        }
    }
    char single[2] = {(char)previous, '\0'};
    if (previous == '&' || previous == '|') {
        int i = previous == '&' ? AND : OR;
        setToken(tokenMap[i].tkCodeVal, tokenMap[i].tkCode, single);
        setErrors(nowLine, 'a');
        return;
    }
    for (int i = DOUBLEEND; i < MAXTOKENTYPE; i++) {
        if (strcmp(single, tokenMap[i].tkName) == 0) {
            setToken(tokenMap[i].tkCodeVal, tokenMap[i].tkCode, single);
            return;
        }
    }
    sourceError(nowLine, "unrecognized character");
}
