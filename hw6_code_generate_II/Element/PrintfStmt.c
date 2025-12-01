#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//PrintfStmt → 'printf''('StringConst {','Exp}')'';' // i, j, l
void dealPrintfStmt(Node* PrintfStmt) {
    dealToken(PrintfStmt, PRINTFTK, "printf");

    dealToken(PrintfStmt, LPARENT, "(");

    dealToken(PrintfStmt, STRCON, tokens[idx].tkName);

    while (tokens[idx].tkCodeVal == COMMA) {//loop till no ,
        dealToken(PrintfStmt, COMMA, ",");

        Node* Exp = initialNode(ExpNd, "<Exp>", PrintfStmt, "");
        dealExp(Exp);
    }

    //error j
    if (tokens[idx].tkCodeVal != RPARENT) {
        PrintfStmt->ndError = true;
        isError = true;
        setErrors(tokens[idx - 1].tkLine, 'j');
    } else {
        dealToken(PrintfStmt, RPARENT, ")");
    }

    //error i
    if (tokens[idx].tkCodeVal != SEMICN) {
        PrintfStmt->ndError = true;
        isError = true;
        setErrors(tokens[idx - 1].tkLine, 'i');
        return;
    }
    dealToken(PrintfStmt, SEMICN, ";");
}

int processPrintfStmt(Node* PrintfStmt) {
    int i = 0;
    int expectFormatSignCount, trueFormatSignCount = 0;
    int Mode[2] = {NORMALEXP, 0};
    processToken(PrintfStmt->children[i++], "PRINTFTK");
    processToken(PrintfStmt->children[i++], "LPARENT");
    expectFormatSignCount =  processToken(PrintfStmt->children[i++], "STRCON");
    while(i != PrintfStmt->childCount && strcmp(PrintfStmt->children[i]->content, ",") == 0) {
        processToken(PrintfStmt->children[i++], "COMMA");
        processExp(PrintfStmt->children[i++], Mode);
        trueFormatSignCount++;
    }
    if (PrintfStmt->ndError == false) {
        processToken(PrintfStmt->children[i++], "RPARENT");
        processToken(PrintfStmt->children[i++], "SEMICN");
    } else if (i == PrintfStmt->childCount - 1) {
        if (strcmp(PrintfStmt->children[i]->content, ")") == 0) processToken(PrintfStmt->children[i++], "RPARENT");
        else processToken(PrintfStmt->children[i++], "SEMICN");
    }

    // error l
    if (expectFormatSignCount != trueFormatSignCount) {
        int errorLine = tokens[PrintfStmt->ndTkIdx].tkLine;
        setErrors(errorLine, 'l');
    }

    return 0;
}

int LLVMPrintfStmt(Node* PrintfStmt) {
    addFuncInside(PrintfStmt, NO_JR, NO_LABEL, "PrintfStmt", LLVM__PRINTFSTMT);
    return 0;
}