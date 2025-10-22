#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

Node* dealToken(Node* father, int TkCode, char* content) {
    if (tokens[idx].tkCode == TkCode) {
        Node* Token = initialNode(TokenNd, content, father, tokens[idx].code);
        idx++;
        return Token;
    } else {
        printf("can't dealToken!! idx:%d,expected:%d,true:%d\n", idx, TkCode, tokens[idx].tkCode);
        return NULL;
    }
}