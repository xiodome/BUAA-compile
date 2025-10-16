#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<ctype.h>

#include"../global.h"

/*--------------GLOBAL--------------*/
FILE* LEXER = NULL;
token* tokens = NULL;
int tokenCount = 0;
int lineCount = 1;
char ch = '\0';

void Lexer() {
    loop();
    
    if (isError == true) {
        fprintfErrors();
        //fprintfLexer();
    } else {
        fprintfLexer();
    }
}

int getcUsed = 0;
char newGetc() {
    char temp = getc(TESTFILE);
    getcUsed++;
    if (temp == '\n') lineCount++;
    return temp;
}

/*
 *D:\\Workspace\\github\\BUAA-compile\\hw3_syntax_analysis\\
 */
void fprintfLexer() {
    LEXER = fopen("lexer.txt", "w");
    if (LEXER == NULL) {
        printf("can't open lexer.txt!\n");
    }
        
    for (int i = 0; i < tokenCount; i++) {
        fprintf(LEXER, "%s %s\n", tokens[i].code, tokens[i].tkName);
    }
    fclose(LEXER);
}

void loop() {
    ch = newGetc();
    /*-----------------------------------处理部分-----------------------------------*/
    while (ch != EOF) {
        getcUsed = 0;
        /*----------skip space----------*/
        skipSpace(); //处理完后ch指向第一个非空白符
        /*----------skip comment----------*/
        dealComment();     
        /*----------skip StringConst----------*/
        if (ch == '"') skipStringConst(); //处理完后ch指向第一个非字符串符
        /*----------skip IntConst----------*/
        if (isdigit(ch)) skipIntConst(); //处理完后ch指向第一个非常数符
        /*----------skip Ident----------*/
        //标识符分两种，定义的标识符和固定标识符
        if (isalpha(ch) || ch == '_') skipIdent(); //处理完后ch指向第一个非标识符符
        /*----------skip symbol----------*/
        //不处理除号/，除号在注释处单独处理
        if (ch != '/') skipSymbol(); //此处处理完指向下一个字符  

        if (getcUsed == 0) ch = newGetc(); //若是没有前进的话自动更新
    }
}

void freeLexer() {
    free(tokens);
    tokens = NULL;
    tokenCount = 0;
    lineCount = 0;
    ch = '\0';
}
