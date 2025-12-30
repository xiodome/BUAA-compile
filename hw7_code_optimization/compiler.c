#include<stdio.h>
#include<stdlib.h>

#include"global.h"

// 测试用 & C:/Users/27138/AppData/Local/Programs/Python/Python39/python.exe d:/Workspace/python/ParserTest/run_tests.py symbol

/*--------------GLOBAL--------------*/
FILE* TESTFILE = NULL;
int optimizationLevel_midend = OPTIMIZATION_LEVEL_BASIC; // 中端优化等级
int optimizationLevel_backend = OPTIMIZATION_LEVEL_BASIC; // 后端优化等级

int main() {
    /* 当前工作目录是：E:\gcc15.2.0\mingw64\bin
     * fopen中的路径如上，提交时要改成相对路径
     * 平时输入： D:\\Workspace\\github\\BUAA-compile\\hw7_code_optimization\\Output\\
     */
    TESTFILE = fopen("D:\\Workspace\\github\\BUAA-compile\\hw7_code_optimization\\Output\\testfile.txt", "r");
    if (TESTFILE == NULL) {
        printf("can't open testfile.txt!\n");
        return 1;
    }
    
    Lexer();
    printf("Lexer finished!\n");

    Parser();
    printf("Parser finished!\n");

    Symbol();
    printf("Symbol finished!\n");

    if (isError == false) {
        LLVM();
        printf("LLVM finished!\n");

        LLVMOptimization(optimizationLevel_midend);
        printf("Mid-end finished! LEVEL:%d\n", optimizationLevel_midend);
        
        Mips();
        printf("MIPS finished!\n");
    } else printf("testfile wrong!\n");
    

    fclose(TESTFILE);
    freeLexer();    
    freeParser();    
    freeSymbol();    
    if (isError == false) {
        freeLLVM();    
        freeMidEnd(optimizationLevel_midend);
        freeMIPS();
        if (optimizationLevel_backend >= OPTIMIZATION_LEVEL_BASIC) freeAnalysisMoudle();
    }
    freeError();
    
    return 0;   
}