#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<stdbool.h>
#include<ctype.h>
#include"lexer.h"

token tokens[MAXTOKENCOUNT];
int count = 0;

bool isError = false;
int errorLine = -1;
int errorCode;

FILE* INPUT;
int lineCount = 1;
char ch;

int getcUsed = 0;

int commentType = NO_COMMENT;
bool isStringConst = false;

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

char newGetc() {
    char temp = getc(INPUT);
    getcUsed++;
    if (temp == '\n') lineCount++;
    return temp;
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
    while ((ch = newGetc()) != '"') {
        if (ch == EOF) return;
        buf->buf[index++] = ch;
    }
    buf->buf[index++] = ch;
    buf->buf[index] = '\0';
    
    tokens[count].tkCode = STRCON;
    strcpy(tokens[count].code, "STRCON");
    strcpy(tokens[count].tkName, buf->buf);
    count++;
    free(buf);

    ch = newGetc(); /*****************/
}

void skipIntConst() {
    Buf* buf = initialBuf();
    int index = 0;

    buf->buf[index++] = ch;
    ch = newGetc();
    while (isdigit(ch)) {    
        buf->buf[index++] = ch;
        ch = newGetc(); /*****************/
    }
    buf->buf[index] = '\0';

    if (buf->buf[0] == '0' && index > 1) {
        printf("intconst should not begin with 0!\n");
        return;
    }

    tokens[count].tkCode = INTCON;
    strcpy(tokens[count].code, "INTCON");
    strcpy(tokens[count].tkName, buf->buf);
    count++;
    free(buf);
}

void skipIdent() {
    Buf* buf = initialBuf();
    int index = 0;

    buf->buf[index++] = ch;
    ch = newGetc();
    while (isdigit(ch) || isalpha(ch) || ch == '_') {    
        buf->buf[index++] = ch;
        if (isdigit(ch)) buf->hasDigit = true;
        ch = newGetc(); /*****************/
    }
    buf->buf[index] = '\0';

    strcpy(tokens[count].tkName, buf->buf);
    if (buf->hasDigit == true) { //有数字的不是固定标识符
        strcpy(tokens[count].code, "IDENFR");
        tokens[count].tkCode = 2;
        count++;
    } else {
        dealIdent(buf->buf);
    } 
    free(buf);
}

void skipSymbol() {
    char lastCh = ch;
    ch = newGetc(); /************/
    if (ch != EOF) {
        char str1[3] = {lastCh, ch, '\0'};  //处理双目运算符
        for (int i = CONIDENTEND; i < DOUBLEEND; i++) {
            if (strcmp(str1, tokenMap[i].tkName) == 0) {
                tokens[count].tkCode = tokenMap[i].tkCode;
                strcpy(tokens[count].code, tokenMap[i].code); 
                strcpy(tokens[count].tkName, tokenMap[i].tkName);
                count++;
                ch = newGetc(); //跳到下一个ch
                return;
            }
        }
    }

    char str2[2] = {lastCh, '\0'};
    //error a
    if (lastCh == '&' || lastCh == '|') {
        int i = (lastCh == '&')? AND : OR;
        tokens[count].tkCode = tokenMap[i].tkCode;
        strcpy(tokens[count].code, tokenMap[i].code); 
        strcpy(tokens[count].tkName, str2);
        count++;

        isError = true;
        errorLine = lineCount;
        errorCode = 'a';
        return;
    }

    for (int i = DOUBLEEND; i < MAXTOKENTYPE; i++) { //处理单目运算符
        if (strcmp(str2, tokenMap[i].tkName) == 0) {
            tokens[count].tkCode = tokenMap[i].tkCode;
            strcpy(tokens[count].code, tokenMap[i].code); 
            strcpy(tokens[count].tkName, tokenMap[i].tkName);
            count++;
            return;
        }
    }
}

Buf* initialBuf() {
    Buf* buf = malloc(sizeof(*buf));
    strcpy(buf->buf, "");
    buf->hasDigit = false;
    return buf;
}

void dealIdent(char* buf) { //处理全英文的标识符
    for (int i = 0; i < CONIDENTEND; i++) {
        if (strcmp(buf, tokenMap[i].tkName) == 0) {
            tokens[count].tkCode = tokenMap[i].tkCode;
            strcpy(tokens[count].code, tokenMap[i].code); 
            count++;
            return;
        }
    }
    tokens[count].tkCode = IDENFR;
    strcpy(tokens[count].code, "IDENFR"); 
    count++;
}

void Lexer(FILE* IN) {
    INPUT = IN;
    ch = newGetc();
    /*-----------------------------------处理部分-----------------------------------*/
    while (ch != EOF) {
        getcUsed = 0;
        /*----------skip space----------*/
        skipSpace(); //处理完后ch指向第一个非空白符

        /*----------skip comment----------*/
        if (ch == '/') {
            ch = newGetc(); /********/
            if (ch == '/') { commentType = LINE_COMMENT; }
            else if (ch == '*') { commentType = BLOCK_COMMENT; }
            else { //不构成注释 应为除号 此时ch指向除号下一个字符
                tokens[count].tkCode = DIV;
                strcpy(tokens[count].code, "DIV");
                strcpy(tokens[count].tkName, "/");
                count++;
            }
        }
        skipComment(commentType); //处理完后ch指向第一个非注释符
        commentType = NO_COMMENT;
        
        /*----------skip StringConst----------*/
        if (ch == '"') skipStringConst(); //处理完后ch指向第一个非字符串符
        //skip IntConst
        if (isdigit(ch)) skipIntConst(); //处理完后ch指向第一个非常数符

        /*----------skip Ident----------*/
        //标识符分两种，定义的标识符和固定标识符
        if (isalpha(ch) || ch == '_') skipIdent(); //处理完后ch指向第一个非标识符符

        /*----------skip symbol----------*/
        //不处理除号/，除号在注释处单独处理
        if (ch != '/') skipSymbol(); //此处处理完指向下一个字符   

        if (getcUsed == 0) ch = newGetc(); //若是没有前进的话自动更新
    }
    /*-----------------------------------输出部分-----------------------------------*/
    if (isError == true) {
        FILE *ERROR = fopen("error.txt", "w");
        fprintf(ERROR, "%d %c\n", errorLine, errorCode);
        fclose(ERROR);
    } else {
        FILE *OUTPUT = fopen("lexer.txt", "w");
        for (int i = 0; i < count; i++) {
            fprintf(OUTPUT, "%s %s\n", tokens[i].code, tokens[i].tkName);
        }
        fclose(OUTPUT);
    }
}


