#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include"../global.h"

Node* initialNode(int Type, char* Content, Node* Father, char* TkCode) {
    Node* node = malloc(sizeof(Node));
    node->type = Type;
    node->children = NULL;
    node->childCount = 0;
    strcpy(node->content, Content);
    setFather(node, Father);
    strcpy(node->TkCode, TkCode);
    return node;
}

void setFather(Node* son, Node* father) {
    son->father = father;
    if (father != NULL) {
        father->children = realloc(father->children, sizeof(Node*) * (father->childCount + 1));
        father->children[father->childCount] = son;
        father->childCount++;
    }
}

  
void eliminateTree(Node* head, Node* nodes[], int nodeSum) { //还原左递归
    if (nodeSum == 1) {
        setFather(nodes[0], head);
        return;
    }
    Node* left = initialNode(head->type, head->content, NULL, "");
    setFather(nodes[0], left);
    for (int i = 1; i < nodeSum; i+= 2) {
        Node* now = (i == nodeSum - 2) ? head : initialNode(head->type, head->content, NULL, "");
        setFather(left, now);
        setFather(nodes[i], now);
        setFather(nodes[i + 1], now);
        left = now;
    }
}

/*------------------DEAL NODE------------------*/
/*--------------------BEGIN--------------------*/
Node* dealToken(Node* father, int TkCode, char* content) {
    if (tokens[idx].tkCode == TkCode) {
        Node* Token = initialNode(TokenNd, content, father, tokens[idx].code);
        idx++;/********************************************/
        return Token;
    } else {
        printf("can't dealToken!! idx:%d,expected:%d,true:%d\n", idx, TkCode, tokens[idx].tkCode);
        return NULL;
    }
}

//CompUnit → {Decl} {FuncDef} MainFuncDef
void dealCompUnit(Node* CompUnit) {
    while (isDecl()) {
        Node* Decl = initialNode(DeclNd, "<Decl>", CompUnit, "");
        dealDecl(Decl);
    }
    while (isFuncDef()) {
        Node* FuncDef = initialNode(FuncDefNd, "<FuncDef>", CompUnit, "");
        dealFuncDef(FuncDef);
    }
    if (isMainFuncDef()) {
        Node* MainFuncDef = initialNode(MainFuncDefNd, "<MainFuncDef>", CompUnit, "");
        dealMainFuncDef(MainFuncDef);
    } else { //error
        printf("no MainFuncDef!\n");
    }
}

//Decl → ConstDecl | VarDecl
void dealDecl(Node* Decl) {
    if (isConstDecl()) {
        Node* ConstDecl = initialNode(ConstDeclNd, "<ConstDecl>", Decl, "");
        dealConstDecl(ConstDecl);
    } else if (isVarDecl()) {
        Node* VarDecl = initialNode(VarDeclNd, "<VarDecl>", Decl, "");
        dealVarDecl(VarDecl);
    } else {
        printf("unknown Decl type! idx:%d\n", idx);
    }
}

//ConstDecl → 'const' BType ConstDef { ',' ConstDef } ';'
void dealConstDecl(Node* ConstDecl) {
    dealToken(ConstDecl, CONSTTK, "const");

    Node* BType = initialNode(BTypeNd, "<BType>", ConstDecl, "");
    dealBType(BType);

    Node* ConstDef = initialNode(ConstDefNd, "<ConstDef>", ConstDecl, "");
    dealConstDef(ConstDef);

    while(tokens[idx].tkCode == COMMA) { // loop till no ,
        dealToken(ConstDecl, COMMA, ",");

        Node* ConstDef = initialNode(ConstDefNd, "<ConstDef>", ConstDecl, "");
        dealConstDef(ConstDef);
    }

    //error i
    if (tokens[idx].tkCode != SEMICN) {
        isError = true;
        setErrors(tokens[idx - 1].tkLine, 'i');
        return;
    }
    dealToken(ConstDecl, SEMICN, ";");
}

//BType → 'int'
void dealBType(Node* Btype) {
    dealToken(Btype, INTTK, "int");
}

//ConstDef → Ident [ '[' ConstExp ']' ] '=' ConstInitVal
void dealConstDef(Node* ConstDef) {
    dealToken(ConstDef, IDENFR, tokens[idx].tkName);

    if (tokens[idx].tkCode == LBRACK) {
        dealToken(ConstDef, LBRACK, "[");

        Node* ConstExp = initialNode(ConstExpNd, "<ConstExp>", ConstDef, "");
        dealConstExp(ConstExp);

        //error k
        if (tokens[idx].tkCode != RBRACK) {
            isError = true;
            setErrors(tokens[idx - 1].tkLine, 'k');
        } else {
            dealToken(ConstDef, RBRACK, "]");
        }       
    }

    dealToken(ConstDef, ASSIGN, "=");

    Node* ConstInitVal = initialNode(ConstInitValNd, "<ConstInitVal>", ConstDef, "");
    dealConstInitVal(ConstInitVal);
}

//ConstInitVal → ConstExp | '{' [ ConstExp { ',' ConstExp } ] '}'
void dealConstInitVal(Node* ConstInitVal) {
    if (tokens[idx].tkCode == LBRACE) {
        dealToken(ConstInitVal, LBRACE, "{");

        if (tokens[idx].tkCode != RBRACE) {
            Node* ConstExp = initialNode(ConstExpNd, "<ConstExp>", ConstInitVal, "");
            dealConstExp(ConstExp);
        }

        while (tokens[idx].tkCode == COMMA) { //loop till no ,
            dealToken(ConstInitVal, COMMA, ",");

            Node* ConstExp = initialNode(ConstExpNd, "<ConstExp>", ConstInitVal, "");
            dealConstExp(ConstExp);
        }
        
        dealToken(ConstInitVal, RBRACE, "}");
    } else if (isConstExp()) {
        Node* ConstExp = initialNode(ConstExpNd, "<ConstExp>", ConstInitVal, "");
        dealConstExp(ConstExp);
    } else {
        printf("unknown ConstInitVal type! idx:%d\n", idx);
    }
}

//VarDecl → [ 'static' ] BType VarDef { ',' VarDef } ';'
void dealVarDecl(Node* VarDecl) {
    if (tokens[idx].tkCode == STATICTK) {
        dealToken(VarDecl, STATICTK, "static");
    }

    Node* BType = initialNode(BTypeNd, "<BType>", VarDecl, "");
    dealBType(BType);

    Node* VarDef = initialNode(VarDefNd, "<VarDef>", VarDecl, "");
    dealVarDef(VarDef);

    while (tokens[idx].tkCode == COMMA) { //loop till no ,
        dealToken(VarDecl, COMMA, ",");

        Node* VarDef = initialNode(VarDefNd, "<VarDef>", VarDecl, "");
        dealVarDef(VarDef);
    }
    
    //error i
    if (tokens[idx].tkCode != SEMICN) {
        isError = true;
        setErrors(tokens[idx - 1].tkLine, 'i');
        return;
    }
    dealToken(VarDecl, SEMICN, ";");
}

//VarDef → Ident [ '[' ConstExp ']' ] | Ident [ '[' ConstExp ']' ] '=' InitVal
void dealVarDef(Node* VarDef) {
    dealToken(VarDef, IDENFR, tokens[idx].tkName);

    if (tokens[idx].tkCode == LBRACK) {
        dealToken(VarDef, LBRACK, "[");

        Node* ConstExp = initialNode(ConstExpNd, "<ConstExp>", VarDef, "");
        dealConstExp(ConstExp);

        //error k
        if (tokens[idx].tkCode != RBRACK) {
            isError = true;
            setErrors(tokens[idx - 1].tkLine, 'k');
        } else {
            dealToken(VarDef, RBRACK, "]");
        }
    }    

    if (tokens[idx].tkCode == ASSIGN) {
        dealToken(VarDef, ASSIGN, "=");

        Node* InitVal = initialNode(InitValNd, "<InitVal>", VarDef, "");
        dealInitVal(InitVal);
    }
}

//InitVal → Exp | '{' [ Exp { ',' Exp } ] '}'
void dealInitVal(Node* InitVal) {
    if (tokens[idx].tkCode == LBRACE) {
        dealToken(InitVal, LBRACE, "{");

        if (tokens[idx].tkCode != RBRACE) {
            Node* Exp = initialNode(ExpNd, "<Exp>", InitVal, "");
            dealExp(Exp);
        }

        while (tokens[idx].tkCode != RBRACE) { //loop till }
            dealToken(InitVal, COMMA, ",");

            Node* Exp = initialNode(ExpNd, "<Exp>", InitVal, "");
            dealExp(Exp);
        }

        dealToken(InitVal, RBRACE, "}");
    } else if (isExp()) {
        Node* Exp = initialNode(ExpNd, "<Exp>", InitVal, "");
        dealExp(Exp);
    } else {
        printf("unknown InitVal type! idx:%d", idx);
    }
}

//FuncDef → FuncType Ident '(' [FuncFParams] ')' Block
void dealFuncDef(Node* FuncDef) {
    Node* FuncType = initialNode(FuncTypeNd, "<FuncType>", FuncDef, "");
    dealFuncType(FuncType);

    dealToken(FuncDef, IDENFR, tokens[idx].tkName);

    dealToken(FuncDef, LPARENT, "(");

    if (tokens[idx].tkCode == INTTK) {
        Node* FuncFParams = initialNode(FuncFParamNd, "<FuncFParams>", FuncDef, "");
        dealFuncFParams(FuncFParams);
    }

    //error j
    if (tokens[idx].tkCode != RPARENT) {
        isError = true;
        setErrors(tokens[idx - 1].tkLine, 'j');
    } else {
        dealToken(FuncDef, RPARENT, ")");
    }
    
    Node* Block = initialNode(BlockNd, "<Block>", FuncDef, "");
    dealBlock(Block);
}

//MainFuncDef → 'int' 'main' '(' ')' Block
void dealMainFuncDef(Node* MainFuncDef) {
    dealToken(MainFuncDef, INTTK, "int");

    dealToken(MainFuncDef, MAINTK, "main");

    dealToken(MainFuncDef, LPARENT, "(");

    //error j
    if (tokens[idx].tkCode != RPARENT) {
        isError = true;
        setErrors(tokens[idx - 1].tkLine, 'j');
    } else {
        dealToken(MainFuncDef, RPARENT, ")");
    }
    
    Node* Block = initialNode(BlockNd, "<Block>", MainFuncDef, "");
    dealBlock(Block);
}

//FuncType → 'void' | 'int'
void dealFuncType(Node* FuncType) {
    if (tokens[idx].tkCode ==VOIDTK) {
        dealToken(FuncType, VOIDTK, "void");
    } else if (tokens[idx].tkCode == INTTK) {
        dealToken(FuncType, INTTK, "int");
    } else {
        printf ("unknown FuncType type! idx:%d\n", idx);
    }
}

//FuncFParams → FuncFParam { ',' FuncFParam }
void dealFuncFParams(Node* FuncFParams) {
    Node* FuncFParam = initialNode(FuncFParamNd, "<FuncFParam>", FuncFParams, "");
    dealFuncFParam(FuncFParam);

    while (tokens[idx].tkCode == COMMA) { //loop till no ,
        dealToken(FuncFParams, COMMA, ",");

        Node* FuncFParam = initialNode(FuncFParamNd, "<FuncFParam>", FuncFParams, "");
        dealFuncFParam(FuncFParam);
    }
}

//FuncFParam → BType Ident ['[' ']']
void dealFuncFParam(Node* FuncFParam) {
    Node* BType = initialNode(BTypeNd, "<BType>", FuncFParam, "");
    dealBType(BType);

    dealToken(FuncFParam, IDENFR, tokens[idx].tkName);

    if (tokens[idx].tkCode == LBRACK) {
        dealToken(FuncFParam, LBRACK, "[");

        //error k
        if (tokens[idx].tkCode != RBRACK) {
            isError = true;
            setErrors(tokens[idx - 1].tkLine, 'k');
            return;
        }
        dealToken(FuncFParam, RBRACK, "]");
    }
}

//Block → '{' { BlockItem } '}'
void dealBlock(Node* Block) {
    dealToken(Block, LBRACE, "{");
    while (tokens[idx].tkCode != RBRACE) { //loop till }
        Node* BlockItem = initialNode(BlockItemNd, "<BlockItem>", Block, "");
        dealBlockItem(BlockItem);
    }

    dealToken(Block, RBRACE, "}");
}

//BlockItem → Decl | Stmt
void dealBlockItem(Node* BlockItem) {
    if (isDecl()) {
        Node* Decl = initialNode(DeclNd, "<Decl>", BlockItem, "");
        dealDecl(Decl);
    } else if (isStmt()) {
        Node* Stmt = initialNode(StmtNd, "<Stmt>", BlockItem, "");
        dealStmt(Stmt);
    } else {
        printf("unknown BlockItem type! idx:%d\n", idx);
    }
}

/*---------Stmt---------*/
//Stmt → LValStmt | EmptyStmt | BlockStmt | IfStmt | ForsStmt | BreakStmt | ContinueStmt | ReturnStmt | PrintfStmt
void dealStmt(Node* Stmt) {
    if (isLValStmt()) {
        Node* LValStmt = initialNode(LValStmtNd, "<LValStmt>", Stmt, "");
        dealLValStmt(LValStmt);
    } else if (isEmptyStmt()) { //特殊情况
        Node* EmptyStmt = initialNode(EmptyStmtNd, "<EmptyStmt>", Stmt, "");
        dealEmptyStmt(EmptyStmt);
    } else if (isBlockStmt()) {
        Node* BlockStmt = initialNode(BlockStmtNd, "<BlockStmt>", Stmt, "");
        dealBlockStmt(BlockStmt);
    } else if (isIfStmt()) {
        Node* IfStmt = initialNode(IfStmtNd, "<IfStmt>", Stmt, "");
        dealIfStmt(IfStmt);
    } else if (isForsStmt()) {
        Node* ForsStmt = initialNode(ForsStmtNd, "<ForsStmt>", Stmt, "");
        dealForsStmt(ForsStmt);
    } else if (isBreakStmt()) {
        Node* BreakStmt = initialNode(BreakStmtNd, "<BreakStmt>", Stmt, "");
        dealBreakStmt(BreakStmt);
    } else if (isContinueStmt()) {
        Node* ContinueStmt = initialNode(ContinueStmtNd, "<ContinueStmt>", Stmt, "");
        dealContinueStmt(ContinueStmt);
    } else if (isReturnStmt()) {
        Node* ReturnStmt = initialNode(ReturnStmtNd, "<ReturnStmt>", Stmt, "");
        dealReturnStmt(ReturnStmt);
    } else if (isPrintfStmt()) {
        Node* PrintfStmt = initialNode(PrintfStmtNd, "<PrintfStmt>", Stmt, "");
        dealPrintfStmt(PrintfStmt);
    } else {
        printf("unkown Stmt type! idx:%d\n", idx);
    } 
}

//LValStmt → LVal '=' Exp ';'
void dealLValStmt(Node* LValStmt) {
    Node* LVal = initialNode(LValNd, "<LVal>", LValStmt, "");
    dealLVal(LVal);

    dealToken(LValStmt, ASSIGN, "=");

    Node* Exp = initialNode(ExpNd, "<Exp>", LValStmt, "");
    dealExp(Exp);

    //error i
    if (tokens[idx].tkCode != SEMICN) {
        isError = true;
        setErrors(tokens[idx - 1].tkLine, 'i');
        return;
    }
    dealToken(LValStmt, SEMICN, ";");
}

//EmptyStmt → [Exp] ';'
void dealEmptyStmt(Node* EmptyStmt) {
    if (isExp()) {
        Node* Exp = initialNode(ExpNd, "<Exp>", EmptyStmt, "");
        dealExp(Exp);
    }
    
    //error i
    if (tokens[idx].tkCode != SEMICN) {
        isError = true;
        setErrors(tokens[idx - 1].tkLine, 'i');
        return;
    }
    dealToken(EmptyStmt, SEMICN, ";");
}

//BlockStmt → Block
void dealBlockStmt(Node* BlockStmt) {
    Node* Block = initialNode(BlockNd, "<Block>", BlockStmt, "");
    dealBlock(Block);
}

//IfStmt → 'if' '(' Cond ')' Stmt [ 'else' Stmt ]
void dealIfStmt(Node* IfStmt) {
    dealToken(IfStmt, IFTK, "if");

    dealToken(IfStmt, LPARENT, "(");

    Node* Cond = initialNode(CondNd, "<Cond>", IfStmt, "");
    dealCond(Cond);

    //error j
    if (tokens[idx].tkCode != RPARENT) {
        isError = true;
        setErrors(tokens[idx - 1].tkLine, 'j');
    } else {
        dealToken(IfStmt, RPARENT, ")");
    }

    Node* Stmt = initialNode(StmtNd, "<Stmt>", IfStmt, "");
    dealStmt(Stmt);

    if (tokens[idx].tkCode == ELSETK) {
        dealToken(IfStmt, ELSETK, "else");

        Node* Stmt = initialNode(StmtNd, "<Stmt>", IfStmt, "");
        dealStmt(Stmt);
    }
}

//ForsStmt → 'for' '(' [ForStmt] ';' [Cond] ';' [ForStmt] ')' Stmt
void dealForsStmt(Node* ForsStmt) {
    dealToken(ForsStmt, FORTK, "for");

    dealToken(ForsStmt, LPARENT, "(");

    if (tokens[idx].tkCode == IDENFR) {
        Node* ForStmt = initialNode(ForStmtNd, "<ForStmt>", ForsStmt, "");
        dealForStmt(ForStmt);
    }

    dealToken(ForsStmt, SEMICN, ";");

    if (isCond()) {
        Node* Cond = initialNode(CondNd, "<Cond>", ForsStmt, "");
        dealCond(Cond);
    }

    dealToken(ForsStmt, SEMICN, ";");

    if (tokens[idx].tkCode == IDENFR) {
        Node* ForStmt = initialNode(ForStmtNd, "<ForStmt>", ForsStmt, "");
        dealForStmt(ForStmt);
    }

    dealToken(ForsStmt, RPARENT, ")");

    Node* Stmt = initialNode(StmtNd, "<Stmt>", ForsStmt, "");
    dealStmt(Stmt);
}

//BreakStmt → 'break' ';' 
void dealBreakStmt(Node* BreakStmt) {
    dealToken(BreakStmt, BREAKTK, "break");

    //error i
    if (tokens[idx].tkCode != SEMICN) {
        isError = true;
        setErrors(tokens[idx - 1].tkLine, 'i');
        return;
    }
    dealToken(BreakStmt, SEMICN, ";");
}

//ContinueStmt → 'continue' ';' 
void dealContinueStmt(Node* ContinueStmt) {
    dealToken(ContinueStmt, CONTINUETK, "continue");

    //error i
    if (tokens[idx].tkCode != SEMICN) {
        isError = true;
        setErrors(tokens[idx - 1].tkLine, 'i');
        return;
    }
    dealToken(ContinueStmt, SEMICN, ";");
}

//ReturnStmt → 'return' [Exp] ';'
void dealReturnStmt(Node* ReturnStmt) {
    dealToken(ReturnStmt, RETURNTK, "return");

    if (isExp()) {
        Node* Exp = initialNode(ExpNd, "<Exp>", ReturnStmt, "");
        dealExp(Exp);
    }

    //error i
    if (tokens[idx].tkCode != SEMICN) {
        isError = true;
        setErrors(tokens[idx - 1].tkLine, 'i');
        return;
    }
    dealToken(ReturnStmt, SEMICN, ";");
}

//PrintfStmt → 'printf''('StringConst {','Exp}')'';'
void dealPrintfStmt(Node* PrintfStmt) {
    dealToken(PrintfStmt, PRINTFTK, "printf");

    dealToken(PrintfStmt, LPARENT, "(");

    dealToken(PrintfStmt, STRCON, tokens[idx].tkName);

    while (tokens[idx].tkCode == COMMA) {//loop till no ,
        dealToken(PrintfStmt, COMMA, ",");

        Node* Exp = initialNode(ExpNd, "<Exp>", PrintfStmt, "");
        dealExp(Exp);
    }

    //error j
    if (tokens[idx].tkCode != RPARENT) {
        isError = true;
        setErrors(tokens[idx - 1].tkLine, 'j');
    } else {
        dealToken(PrintfStmt, RPARENT, ")");
    }

    //error i
    if (tokens[idx].tkCode != SEMICN) {
        isError = true;
        setErrors(tokens[idx - 1].tkLine, 'i');
        return;
    }
    dealToken(PrintfStmt, SEMICN, ";");
}

/*---------StmtEnd---------*/

//ForStmt → LVal '=' Exp { ',' LVal '=' Exp }
void dealForStmt(Node* ForStmt) {
    Node* LVal = initialNode(LValNd, "<LVal>", ForStmt, "");
    dealLVal(LVal);

    dealToken(ForStmt, ASSIGN, "=");

    Node* Exp = initialNode(ExpNd, "<Exp>", ForStmt, "");
    dealExp(Exp);

    while (tokens[idx].tkCode == COMMA) {//loop till no ,
        dealToken(ForStmt, COMMA, ",");

        Node* LVal = initialNode(LValNd, "<LVal>", ForStmt, "");
        dealLVal(LVal);

        dealToken(ForStmt, ASSIGN, "=");

        Node* Exp = initialNode(ExpNd, "<Exp>", ForStmt, "");
        dealExp(Exp);
    }
}

//Exp → AddExp
void dealExp(Node* Exp) {
    Node* AddExp = initialNode(AddExpNd, "<AddExp>", Exp, "");
    dealAddExp(AddExp);
}

//Cond → LOrExp
void dealCond(Node* Cond) {
    Node* LOrExp = initialNode(LOrExpNd, "<LOrExp>", Cond, "");
    dealLOrExp(LOrExp);
}

//LVal → Ident ['[' Exp ']']
void dealLVal(Node* LVal) {
    dealToken(LVal, IDENFR, tokens[idx].tkName);

    if (tokens[idx].tkCode == LBRACK) {
        dealToken(LVal, LBRACK, "[");

        Node* Exp = initialNode(ExpNd, "<Exp>", LVal, "");
        dealExp(Exp);

        //error k
        if (tokens[idx].tkCode != RBRACK) {
            isError = true;
            setErrors(tokens[idx - 1].tkLine, 'k');
            return;
        }
        dealToken(LVal, RBRACK, "]");
    }
}

//PrimaryExp → '(' Exp ')' | LVal | Number
void dealPrimaryExp(Node* PrimaryExp) {
    if (tokens[idx].tkCode == LPARENT) {
        dealToken(PrimaryExp, LPARENT, "(");

        Node* Exp = initialNode(ExpNd, "<Exp>", PrimaryExp, "");
        dealExp(Exp);

        //error j
        if (tokens[idx].tkCode != RPARENT) {
            isError = true;
            setErrors(tokens[idx - 1].tkLine, 'j');
            return;
        }
        dealToken(PrimaryExp, RPARENT, ")");
    } else if (tokens[idx].tkCode == IDENFR) {
        Node* LVal = initialNode(LValNd, "<LVal>", PrimaryExp, "");
        dealLVal(LVal);
    } else if (tokens[idx].tkCode == INTCON) {
        Node* Number = initialNode(NumberNd, "<Number>", PrimaryExp, "");
        dealNumber(Number);
    } else {
        printf ("unknown PrimaryExp type! idx:%d\n", idx);
    }
}

//Number → IntConst
void dealNumber(Node* Number) {
    dealToken(Number, INTCON, tokens[idx].tkName);
}

//UnaryExp → PrimaryExp | Ident '(' [FuncRParams] ')' | UnaryOp UnaryExp
void dealUnaryExp(Node* UnaryExp) {
    if (isPrimaryExp()) {
        Node* PrimaryExp = initialNode(PrimaryExpNd, "<PrimaryExp>", UnaryExp, "");
        dealPrimaryExp(PrimaryExp);
    } else if (isFuncUsed()) {
        
        dealToken(UnaryExp, IDENFR, tokens[idx].tkName);

        dealToken(UnaryExp, LPARENT, "(");

        if (isFuncRParams()) {
            Node* FuncRParams = initialNode(FuncRParamsNd, "<FuncRParams>", UnaryExp, "");
            dealFuncRParams(FuncRParams);
        }

        //error j
        if (tokens[idx].tkCode != RPARENT) {
            isError = true;
            setErrors(tokens[idx - 1].tkLine, 'j');
            return;
        } 
        dealToken(UnaryExp, RPARENT, ")");
    } else if (isUnaryOp()) {
        Node* UnaryOp = initialNode(UnaryOpNd, "<UnaryOp>", UnaryExp, "");
        dealUnaryOp(UnaryOp);

        Node* TempUnaryExp = initialNode(UnaryExpNd, "<UnaryExp>", UnaryExp, "");
        dealUnaryExp(TempUnaryExp);
    } else {
        printf("unkown UnaryExp type! idx:%d\n", idx);
    }
}

//UnaryOp → '+' | '−' | '!'
void dealUnaryOp(Node* UnaryOp) {
    dealToken(UnaryOp, tokens[idx].tkCode, tokens[idx].tkName);
}

//FuncRParams → Exp { ',' Exp }
void dealFuncRParams(Node* FuncRParams) {
    Node* Exp = initialNode(ExpNd, "<Exp>", FuncRParams, "");
    dealExp(Exp);

    while (tokens[idx].tkCode == COMMA) {//loop till no ,
        dealToken(FuncRParams, COMMA, ",");

        Node* Exp = initialNode(ExpNd, "<Exp>", FuncRParams, "");
        dealExp(Exp);
    }
}

/*------------------------------------需要还原左递归------------------------------------*/
/*-----------------------------------------BEGIN-----------------------------------------*/
//MulExp → UnaryExp | MulExp ('*' | '/' | '%') UnaryExp
//MulExp → UnaryExp { ('*' | '/' | '%') UnaryExp }
void dealMulExp(Node* MulExp) {
    Node* nodes[256] = { NULL };
    int nodeSum = 0;  

    nodes[nodeSum] = initialNode(UnaryExpNd, "<UnaryExp>", NULL, "");
    dealUnaryExp(nodes[nodeSum++]);

    while (isMulOp()) { //loop till no ('*' | '/' | '%')
        nodes[nodeSum++] =  dealToken(NULL, tokens[idx].tkCode, tokens[idx].tkName);

        nodes[nodeSum] = initialNode(UnaryExpNd, "<UnaryExp>", NULL, "");
        dealUnaryExp(nodes[nodeSum++]);
    }

    eliminateTree(MulExp, nodes, nodeSum);
}

//AddExp → MulExp | AddExp ('+' | '−') MulExp
//AddExp → MulExp { ('+' | '−') MulExp }
void dealAddExp(Node* AddExp) {
    Node* nodes[256] = { NULL };
    int nodeSum = 0; 

    nodes[nodeSum] = initialNode(MulExpNd, "<MulExp>", NULL, "");
    dealMulExp(nodes[nodeSum++]);

    while (isAddOp()) { //loop till no ('+' | '−')
        nodes[nodeSum++] = dealToken(NULL, tokens[idx].tkCode, tokens[idx].tkName);

        nodes[nodeSum] = initialNode(MulExpNd, "<MulExp>", NULL, "");
        dealMulExp(nodes[nodeSum++]);
    }

    eliminateTree(AddExp, nodes, nodeSum);
}

//RelExp → AddExp | RelExp ('<' | '>' | '<=' | '>=') AddExp
//RelExp → AddExp { ('<' | '>' | '<=' | '>=') AddExp }
void dealRelExp(Node* RelExp) {
    Node* nodes[256] = { NULL };
    int nodeSum = 0; 

    nodes[nodeSum] = initialNode(AddExpNd, "<AddExp>", NULL, "");
    dealAddExp(nodes[nodeSum++]);

    while (isRelOp()) { //loop till no ('<' | '>' | '<=' | '>=')
        nodes[nodeSum++] =  dealToken(NULL, tokens[idx].tkCode, tokens[idx].tkName);

        nodes[nodeSum] = initialNode(AddExpNd, "<AddExp>", NULL, "");
        dealAddExp(nodes[nodeSum++]);
    }

    eliminateTree(RelExp, nodes, nodeSum);
}

//EqExp → RelExp | EqExp ('==' | '!=') RelExp
//EqExp → RelExp { ('==' | '!=') RelExp }
void dealEqExp(Node* EqExp) {
    Node* nodes[256] = { NULL };
    int nodeSum = 0; 

    nodes[nodeSum] = initialNode(RelExpNd, "<RelExp>", NULL, "");
    dealRelExp(nodes[nodeSum++]);

    while (isEqOp()) { //loop till no ('==' | '!=')
        nodes[nodeSum++] =  dealToken(NULL, tokens[idx].tkCode, tokens[idx].tkName);

        nodes[nodeSum] = initialNode(RelExpNd, "<RelExp>", NULL, "");
        dealRelExp(nodes[nodeSum++]);
    }

    eliminateTree(EqExp, nodes, nodeSum);
}

//LAndExp → EqExp | LAndExp '&&' EqExp
//LAndExp → EqExp { '&&' EqExp }
void dealLAndExp(Node* LAndExp) {
    Node* nodes[256] = { NULL };
    int nodeSum = 0; 

    nodes[nodeSum] = initialNode(EqExpNd, "<EqExp>", NULL, "");
    dealEqExp(nodes[nodeSum++]);

    while (tokens[idx].tkCode == AND) { //loop till no &&
        nodes[nodeSum++] = dealToken(NULL, AND, "&&");

        nodes[nodeSum] = initialNode(EqExpNd, "<EqExp>", NULL, "");
        dealEqExp(nodes[nodeSum++]);
    }

    eliminateTree(LAndExp, nodes, nodeSum);
}

//LOrExp → LAndExp | LOrExp '||' LAndExp
//LOrExp → LAndExp { '||' LAndExp }
void dealLOrExp(Node* LOrExp) {
    Node* nodes[256] = { NULL };
    int nodeSum = 0;

    nodes[nodeSum] = initialNode(LAndExpNd, "<LAndExp>", NULL, "");
    dealLAndExp(nodes[nodeSum++]);

    while (tokens[idx].tkCode == OR) { //loop till no ||
        nodes[nodeSum++] = dealToken(NULL, OR, "||");

        nodes[nodeSum] = initialNode(LAndExpNd, "<LAndExp>", NULL, "");
        dealLAndExp(nodes[nodeSum++]);
    }

    eliminateTree(LOrExp, nodes, nodeSum);
}
/*------------------------------------------END------------------------------------------*/

//ConstExp → AddExp
void dealConstExp(Node* ConstExp) {
    Node* AddExp = initialNode(AddExpNd, "<AddExp>", ConstExp, "");
    dealAddExp(AddExp);
}

/*---------------------END---------------------*/