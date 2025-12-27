#include<stdio.h>
#include<string.h>
#include<stdlib.h>

#include "../global.h"


/*--------------GLOBAL--------------*/
FILE* ERROR = NULL;
bool isError = false;
Error* errors = NULL;
int errorCount = 0;

int errorCapacity = 0; // 当前已分配容量

void setErrors(int ErrorLine, char ErrorCode) {
    //printf("%d %c\n", ErrorLine, ErrorCode);
    // 如果空间不够，就扩容（例如每次扩大一倍）
    if (errorCount >= errorCapacity) {
        errorCapacity = (errorCapacity == 0) ? 8 : errorCapacity * 2;
        errors = realloc(errors, errorCapacity * sizeof(Error));
        if (errors == NULL) {
            fprintf(stderr, "Memory allocation failed!\n");
            exit(EXIT_FAILURE);
        }
    }
    isError = true;
    errors[errorCount].errorLine = ErrorLine;
    errors[errorCount].errorCode = ErrorCode;
    errorCount++;
}

/*
 *D:\\Workspace\\github\\BUAA-compile\\hw7_code_optimization\\Output\\
 */
void fprintfErrors() {
    ERROR = fopen("D:\\Workspace\\github\\BUAA-compile\\hw7_code_optimization\\Output\\error.txt", "w");
    if (ERROR == NULL) {
        printf("can't open error.txt!\n");
    }

    qsort(errors, errorCount, sizeof(Error), cmp);

    for (int i = 0; i < errorCount; i++) {
        fprintf(ERROR, "%d %c\n", errors[i].errorLine, errors[i].errorCode);
    }
    fclose(ERROR);
}

void freeError() {
    free(errors);
    errors = NULL;
    isError = false;
    errorCount = 0;
}

int cmp(const void *a, const void *b) {
    const Error *ea = (const Error *)a;
    const Error *eb = (const Error *)b;
    return ea->errorLine - eb->errorLine; //由小到大排序
}