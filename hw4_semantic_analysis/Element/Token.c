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