#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include "../global.h"

//ForStmt → LVal '=' Exp { ',' LVal '=' Exp }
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