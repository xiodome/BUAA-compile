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
int ch = '\0';

void Lexer() {
    loop();
    
    if (isError == true) {
        fprintfErrors();
        //fprintfLexer();
    } else {
        fprintfLexer();
    }
}

int newGetc() {
    int next = getc(TESTFILE);
    if (next == '\n') lineCount++;
    return next;
}

/*
 */
void fprintfLexer() {
    LEXER = openDump("lexer.txt");
        
    for (int i = 0; i < tokenCount; i++) {
        fprintf(LEXER, "%s %s\n", tokens[i].tkCode, tokens[i].tkName);
    }
    closeOutput(LEXER);
}

void loop() {
    ch = newGetc();
    while (ch != EOF) {
        skipSpace();
        if (ch == EOF) break;
        if (ch == '/') dealComment();
        else if (ch == '"') skipStringConst();
        else if (isdigit(ch)) skipIntConst();
        else if (isalpha(ch) || ch == '_') skipIdent();
        else skipSymbol();
    }
    /* One initialized sentinel; it is not part of the token output. */
    setToken(-1, "EOF", "");
    tokenCount--;
}

void freeLexer() {
    free(tokens);
    tokens = NULL;
    tokenCount = 0;
    lineCount = 0;
    ch = '\0';
}
