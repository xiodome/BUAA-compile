#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include"../global.h"

Node* initialNode(int Type, char* NdContent, Node* Father, char* TkCode) {
    Node* node = malloc(sizeof(Node));
    node->type = Type;
    node->children = NULL;
    node->childCount = 0;
    node->ndError = false;
    node->ndTkIdx = idx;

    node->locate[0] = -1; // 初始化为没有
    node->locate[1] = -1;
    
    strcpy(node->content, NdContent);
    setFather(node, Father);
    strcpy(node->TkCode, TkCode);
    return node;
}

void setFather(Node* son, Node* father) {
    son->father = father;
    if (father != NULL) {
        father->children = realloc(father->children, sizeof(Node*) * (father->childCount + 1));
        father->children[father->childCount] = son;
        father->childCount++;
    }
}

void eliminateTree(Node* head, Node* nodes[], int nodeSum) { //还原左递归
    if (nodeSum == 1) {
        setFather(nodes[0], head);
        return;
    }
    Node* left = initialNode(head->type, head->content, NULL, "");
    setFather(nodes[0], left);
    for (int i = 1; i < nodeSum; i+= 2) {
        Node* now = (i == nodeSum - 2) ? head : initialNode(head->type, head->content, NULL, "");
        setFather(left, now);
        setFather(nodes[i], now);
        setFather(nodes[i + 1], now);
        left = now;
    }
}