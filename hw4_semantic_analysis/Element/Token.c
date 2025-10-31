#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

Node* dealToken(Node* father, int TkCodeVal, char* NdContent) {
    if (tokens[idx].tkCodeVal == TkCodeVal) {
        Node* Token = initialNode(TokenNd, NdContent, father, tokens[idx].tkCode);
        idx++;
        return Token;
    } else {
        printf("can't dealToken!! idx:%d,expected:%d,true:%d\n", idx, TkCodeVal, tokens[idx].tkCodeVal);
        return NULL;
    }
}

int processToken(Node* token, char* expectTkCode) {
    int tkIdx = token->ndTkIdx;
    if (strcmp(token->TkCode, expectTkCode) == 0) {
        //printf("%d: %s\n",tkIdx+1, tokens[tkIdx].tkName);
        if (strcmp(expectTkCode, "STRCON") == 0) { //处理printf
            return getFormatSignCount(token->content);
        }
        return tokens[tkIdx].tkCodeVal;
    } else {
        printf("can't processToken!! expect:%s,true:%s, name:%s, idx:%d\n", expectTkCode, token->TkCode, tokens[tkIdx].tkName, tkIdx);
        return -1;
    }    
}