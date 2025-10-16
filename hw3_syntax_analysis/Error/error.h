#ifndef ERROR_H
#define ERROR_H

#define MAXERRORCOUNT 100

typedef struct Error Error;
struct Error {
    int errorLine;
    char errorCode;
};

//error.c
void setErrors(int ErrorLine, char ErrorCode);
void fprintfErrors();
void freeError();

#endif