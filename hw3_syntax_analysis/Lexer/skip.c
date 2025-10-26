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

int commentType = NO_COMMENT;

int tokenCapacity = 0; // 当前已分配容量

void setToken(int TkCoke, char* Code, char* TkName) {
    // 如果空间不够，就扩容（例如每次扩大一倍）
    if (tokenCount >= tokenCapacity) {
        tokenCapacity = (tokenCapacity == 0) ? 8 : tokenCapacity * 2;
        tokens = realloc(tokens, tokenCapacity * sizeof(token));
        if (tokens == NULL) {
            fprintf(stderr, "Memory allocation failed!\n");
            exit(EXIT_FAILURE);
        }
    }
    tokens[tokenCount].tkCode = TkCoke;
    tokens[tokenCount].tkLine = nowLine;
    strcpy(tokens[tokenCount].code, Code);
    strcpy(tokens[tokenCount].tkName, TkName);
    tokenCount++;
}

void dealComment() { //处理注释
    if (ch == '/') { 
            nowLine = lineCount;
            ch = newGetc(); /********/
            if (ch == '/') { commentType = LINE_COMMENT; }
            else if (ch == '*') { commentType = BLOCK_COMMENT; }
            else { //不构成注释 应为除号 此时ch指向除号下一个字符
                setToken(DIV, "DIV", "/");
            }
        }
        skipComment(commentType); //处理完后ch指向第一个非注释符
        commentType = NO_COMMENT;
}

void dealIdent(char* buf) { //处理全英文的标识符
    for (int i = 0; i < CONIDENTEND; i++) {
        if (strcmp(buf, tokenMap[i].tkName) == 0) {
            setToken(tokenMap[i].tkCode, tokenMap[i].code, buf);
            return;
        }
    }
    setToken(IDENFR, "IDENFR", buf);
}

Buf* initialBuf() {
    Buf* buf = malloc(sizeof(*buf));
    strcpy(buf->buf, "");
    buf->hasDigit = false;
    return buf;
}

void skipSpace() {
    while(1) {       
        if (ch == ' ' || ch == '\n' || ch == '\t') {
            ch = newGetc();
        } else {
            break;
        }
    }
}

void skipComment(int commentType) {
    switch (commentType) {
    case NO_COMMENT: 
        break;

    case LINE_COMMENT: 
        while (ch != '\n' && ch != EOF) {
            ch = newGetc();
        }
        if (ch != EOF) {
            ch = newGetc(); // 读入下一行的第一个字符
        }
        break;

    case BLOCK_COMMENT: 
        ;
        int commentDepth = 1;
        char lastCh = newGetc();
        ch = newGetc();
        while (commentDepth) {
            if (ch == EOF) {
                printf("comment does not finish!\n");
                return;
            }

            if (lastCh == '*' && ch == '/') commentDepth--;
            lastCh = ch;
            ch = newGetc(); /*****************/
        }
        break;

    default:
        printf("wrong comment type!\n");
        return;
        break;
    }
}

void skipStringConst() {
    Buf* buf = initialBuf();
    int index = 0;
    
    buf->buf[index++] = ch;
    while ((ch = newGetc()) != '"') { /************/
        nowLine = lineCount;
        if (ch == EOF) {
            free(buf);
            return;
        }
        buf->buf[index++] = ch;
    }
    buf->buf[index++] = ch;
    buf->buf[index] = '\0';
    
    setToken(STRCON, "STRCON", buf->buf);
    free(buf);

    ch = newGetc(); /*****************/
}

void skipIntConst() {
    Buf* buf = initialBuf();
    int index = 0;

    buf->buf[index++] = ch;
    ch = newGetc();
    while (isdigit(ch)) {  
        nowLine = lineCount;  
        buf->buf[index++] = ch;
        ch = newGetc(); /*****************/
    }
    buf->buf[index] = '\0';

    if (buf->buf[0] == '0' && index > 1) {
        free(buf);
        printf("intconst should not begin with 0!\n");
        return;
    }

    setToken(INTCON, "INTCON", buf->buf);
    free(buf);
}

void skipIdent() {
    Buf* buf = initialBuf();
    int index = 0;

    nowLine = lineCount;
    buf->buf[index++] = ch;   
    ch = newGetc();
    while (isdigit(ch) || isalpha(ch) || ch == '_') {    
        buf->buf[index++] = ch;
        if (isdigit(ch)) buf->hasDigit = true;
        ch = newGetc(); /*****************/
    }
    buf->buf[index] = '\0';

    if (buf->hasDigit == true) { //有数字的不是固定标识符
        setToken(IDENFR, "IDENFR", buf->buf);
    } else {
        dealIdent(buf->buf);
    } 
    free(buf);
}

void skipSymbol() {
    nowLine = lineCount;
    char lastCh = ch;
    ch = newGetc(); /************/
    if (ch != EOF) {
        char str1[3] = {lastCh, ch, '\0'};  //处理双目运算符
        for (int i = CONIDENTEND; i < DOUBLEEND; i++) {
            if (strcmp(str1, tokenMap[i].tkName) == 0) {
                setToken(tokenMap[i].tkCode, tokenMap[i].code, str1);
                ch = newGetc(); //跳到下一个ch
                return;
            }
        }
    }

    char str2[2] = {lastCh, '\0'};
    //error a
    if (lastCh == '&' || lastCh == '|') {
        int i = (lastCh == '&')? AND : OR;
        setToken(tokenMap[i].tkCode, tokenMap[i].code, str2);

        isError = true;
        setErrors(lineCount, 'a');
        return;
    }

    for (int i = DOUBLEEND; i < MAXTOKENTYPE; i++) { //处理单目运算符
        if (strcmp(str2, tokenMap[i].tkName) == 0) {
            setToken(tokenMap[i].tkCode, tokenMap[i].code, str2);
            return;
        }
    }
}
