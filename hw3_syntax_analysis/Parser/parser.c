#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include"../global.h"

/*--------------GLOBAL--------------*/
FILE* PARSER = NULL;
Node* CompUnit = NULL;
int idx = 0;

/*
 *D:\\Workspace\\github\\BUAA-compile\\hw3_syntax_analysis\\
 */
void fprintfParser() {
    PARSER = fopen("parser.txt", "w");
    if (PARSER == NULL) {
        printf("can't open parser.txt!\n");
    }   
    traverse(CompUnit);
    fclose(PARSER);
}

void Parser() {
    CompUnit = initialNode(CompUnitNd, "<CompUnit>", NULL, "");
    dealCompUnit(CompUnit);

    if (isError == true) {
        fprintfErrors();
        //fprintfParser();
    } else {
        fprintfParser();
    }   
}

void traverse(Node* node) {
    if (node == NULL) return;
    // 遍历所有子节点（递归调用）
    for (int i = 0; i < node->childCount; i++) {
        traverse(node->children[i]);
    }
    // 输出信息
    if (node->childCount == 0) {
        // 叶子节点
        fprintf(PARSER, "%s %s\n", node->TkCode, node->content);
    } else {
        // 非叶子节点
        if (needPrintf(node)) fprintf(PARSER, "%s\n", node->content);
        //fprintf(PARSER, "%s\n", node->content);
    }
}

bool needPrintf(Node* node) {
    if (node->type >= LValStmtNd && node->type <= PrintfStmtNd) return false;
    if (node->type == BTypeNd || node->type == BlockItemNd || node->type == DeclNd) return false;
    return true;
}

void freeNodes(Node* node) {
    if (node == NULL) return;
    //递归释放所有子结点
    for (int i = 0; i < node->childCount; i++) {
        freeNodes(node->children[i]); // 递归释放子节点
    }
    //释放子节点指针数组
    free(node->children);
    //释放自己
    free(node);
}

void freeParser() {
    freeNodes(CompUnit);
    CompUnit = NULL;
    idx = 0;
}