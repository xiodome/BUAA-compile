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
    int isConst;
    isConst = processLVal(ForStmt->children[i++]);
    
    // error h
    if (isConst) {
        int errorLine = tokens[ForStmt->ndTkIdx].tkLine;
        setErrors(errorLine, 'h');
    }

    processToken(ForStmt->children[i++], "ASSIGN");
    processExp(ForStmt->children[i++]);
    while(i != ForStmt->childCount && strcmp(ForStmt->children[i]->content, ",") == 0) {
        processToken(ForStmt->children[i++], "COMMA");
        isConst = processLVal(ForStmt->children[i++]);

        // error h
        if (isConst) {
            int errorLine = tokens[ForStmt->ndTkIdx].tkLine;
            setErrors(errorLine, 'h');
    }

        processToken(ForStmt->children[i++], "ASSIGN");
        processExp(ForStmt->children[i++]);
    }
    
    return 0;
}