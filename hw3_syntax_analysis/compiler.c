#include<stdio.h>
#include<stdlib.h>

#include"global.h"

/*--------------GLOBAL--------------*/
FILE* TESTFILE = NULL;


int main() {
    /* 当前工作目录是：E:\gcc15.2.0\mingw64\bin
     * fopen中的路径如上，提交时要改成相对路径
     * 平时输入用： D:\\Workspace\\github\\BUAA-compile\\hw3_syntax_analysis\\testfile.txt
     * 平时输出用： D:\\Workspace\\github\\BUAA-compile\\hw3_syntax_analysis\\lexer.txt
     */
    TESTFILE = fopen("D:\\Workspace\\github\\BUAA-compile\\hw3_syntax_analysis\\testfile.txt", "r");
    if (TESTFILE == NULL) {
        printf("can't open testfile.txt!\n");
        return 1;
    }
    
    Lexer();
    //printf("Lexer finished!\n");

    Parser();
    //printf("Parser finished!\n");

    fclose(TESTFILE);
    freeLexer();
    freeParser();
    freeError();
    return 0;   
}