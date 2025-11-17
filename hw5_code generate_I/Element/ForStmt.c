#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//ForStmt → LVal '=' Exp { ',' LVal '=' Exp } // h
void dealForStmt(Node* ForStmt) {
    Node* LVal = initialNode(LValNd, "<LVal>", ForStmt, "");
    dealLVal(LVal);

    dealToken(ForStmt, ASSIGN, "=");

    Node* Exp = initialNode(ExpNd, "<Exp>", ForStmt, "");
    dealExp(Exp);

    while (tokens[idx].tkCodeVal == COMMA) {//loop till no ,
        dealToken(ForStmt, COMMA, ",");

        Node* LVal = initialNode(LValNd, "<LVal>", ForStmt, "");
        dealLVal(LVal);

        dealToken(ForStmt, ASSIGN, "=");

        Node* Exp = initialNode(ExpNd, "<Exp>", ForStmt, "");
        dealExp(Exp);
    }
}

int processForStmt(Node* ForStmt) {
    int i = 0;
    int varType;
    int Mode[2] = {NORMALEXP, 0};
    varType = processLVal(ForStmt->children[i++], Mode);
    if (i >= ForStmt->childCount) return 0;
    
    // error h
    if (varType == CONSTINT || varType == CONSTINTARRAY) {
        int errorLine = tokens[ForStmt->ndTkIdx].tkLine;
        setErrors(errorLine, 'h');
    }

    processToken(ForStmt->children[i++], "ASSIGN");
    if (i >= ForStmt->childCount) return 0;
    processExp(ForStmt->children[i++], Mode);
    if (i >= ForStmt->childCount) return 0;
    while(i != ForStmt->childCount && strcmp(ForStmt->children[i]->content, ",") == 0) {
        processToken(ForStmt->children[i++], "COMMA");
        if (i >= ForStmt->childCount) return 0;
        varType = processLVal(ForStmt->children[i++], Mode);
        if (i >= ForStmt->childCount) return 0;

        // error h
        if (varType == CONSTINT || varType == CONSTINTARRAY) {
            int errorLine = tokens[ForStmt->ndTkIdx].tkLine;
            setErrors(errorLine, 'h');
    }

        processToken(ForStmt->children[i++], "ASSIGN");
        if (i >= ForStmt->childCount) return 0;
        processExp(ForStmt->children[i++], Mode);
    }
    
    return 0;
}