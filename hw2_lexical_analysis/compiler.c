#include<stdio.h>
#include<stdlib.h>
#include"Lexer/lexer.h"

int main() {
    /* 当前工作目录是：E:\gcc15.2.0\mingw64\bin
     * fopen中的路径如上，提交时要改成相对路径
     * 平时输入用： D:\\Workspace\\github\\BUAA-compile\\hw2_lexical_analysis\\testfile.txt
     * 平时输出用： D:\\Workspace\\github\\BUAA-compile\\hw2_lexical_analysis\\lexer.txt
     */
    FILE *INPUT = fopen("D:\\Workspace\\github\\BUAA-compile\\hw2_lexical_analysis\\testfile.txt", "r");
    if (INPUT == NULL) {
        printf("can't open testfile.txt!\n");
        return 1;
    }
    FILE *OUTPUT = fopen("D:\\Workspace\\github\\BUAA-compile\\hw2_lexical_analysis\\lexer.txt", "w");
    if (OUTPUT == NULL) {
        printf("can't creat lexer.txt!\n");
        return 1;
    }

    Lexer(INPUT, OUTPUT);

    fclose(INPUT);
    fclose(OUTPUT);

    return 0;   
}