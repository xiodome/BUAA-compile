#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include"../global.h"

/*--------------GLOBAL--------------*/
FILE* PARSER = NULL;
Node* CompUnit = NULL;
int idx = 0;

void Parser() {
    CompUnit = initialNode(CompUnitNd, "<CompUnit>", NULL, "");
    dealCompUnit(CompUnit);

    if (isError == true) {
        fprintfErrors();
        fprintfParser();
    } else {
        fprintfParser();
    }   
}

/*
 *D:\\Workspace\\github\\BUAA-compile\\hw4_semantic_analysis\\Output\\
 */
void fprintfParser() {
    PARSER = fopen("D:\\Workspace\\github\\BUAA-compile\\hw4_semantic_analysis\\Output\\parser.txt", "w");
    if (PARSER == NULL) {
        printf("can't open parser.txt!\n");
    }   
    traverse(CompUnit);
    fclose(PARSER);
}

void traverse(Node* node) {
    if (node == NULL) return;
    for (int i = 0; i < node->childCount; i++) { //reverse
        traverse(node->children[i]);
    }
    if (node->childCount == 0) { //no children
        fprintf(PARSER, "%s %s\n", node->TkCode, node->content);
    } else {
        //if (needPrintf(node)) fprintf(PARSER, "%s\n", node->content);
        fprintf(PARSER, "%s\n", node->content);
    }
}

bool needPrintf(Node* node) {
    if (node->type >= LValStmtNd && node->type <= PrintfStmtNd) return false;
    if (node->type == BTypeNd || node->type == BlockItemNd || node->type == DeclNd) return false;
    return true;
}

void freeNodes(Node* node) {
    if (node == NULL) return;
    
    for (int i = 0; i < node->childCount; i++) {
        freeNodes(node->children[i]); 
    }
    free(node->children);
    free(node);
}

void freeParser() {
    freeNodes(CompUnit);
    CompUnit = NULL;
    idx = 0;
}