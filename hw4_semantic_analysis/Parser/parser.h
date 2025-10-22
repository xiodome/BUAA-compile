#ifndef PARSER_H
#define PARSER_H

enum nodeType{
    TokenNd,          //0 has content

    CompUnitNd,       //1
    DeclNd,           //2
    ConstDeclNd,      //3
    BTypeNd,          //4 has content
    ConstDefNd,       //5
    ConstInitValNd,   //6
    VarDeclNd,        //7
    VarDefNd,         //8
    InitValNd,        //9
    FuncDefNd,        //10
    MainFuncDefNd,    //11
    FuncTypeNd,       //12 has content
    FuncFParamsNd,    //13
    FuncFParamNd,     //14
    BlockNd,          //15
    BlockItemNd,      //16

    StmtNd,           //17

    ForStmtNd,        //18
    ExpNd,            //19
    CondNd,           //20
    LValNd,           //21
    PrimaryExpNd,     //22
    NumberNd,         //23 has content
    UnaryExpNd,       //24
    UnaryOpNd,        //25 has content
    FuncRParamsNd,    //26
    MulExpNd,         //27
    AddExpNd,         //28
    RelExpNd,         //29
    EqExpNd,          //30
    LAndExpNd,        //31
    LOrExpNd,         //32
    ConstExpNd,       //33

    //stmt types
    LValStmtNd,       //34
    EmptyStmtNd,      //35
    BlockStmtNd,      //36
    IfStmtNd,         //37
    ForsStmtNd,       //38
    BreakStmtNd,      //39 has content
    ContinueStmtNd,   //40 has content
    ReturnStmtNd,     //41
    PrintfStmtNd      //42
};

#define MAXNODESIZE 200 
#define MAXNODECODESIZE 20

//not every Node has content and children
typedef struct Node Node;
struct Node{
    int type;
    char TkCode[MAXNODECODESIZE];
    char content[MAXNODESIZE];
    Node* father;
    Node** children;
    int childCount;
};

//parser.c
void Parser();
void traverse(Node* node);
void fprintfParser();
bool needPrintf(Node* node);
void freeNodes(Node* node);
void freeParser();
//deal.c
Node* initialNode(int Type, char* Content, Node* Father, char* TkCode);
void setFather(Node* son, Node* father);
void eliminateTree(Node* head, Node* nodes[], int nodeSum);

Node* dealToken(Node* father, int TkCode, char* content);
void dealCompUnit(Node* CompUnit);
void dealDecl(Node* Decl);
void dealConstDecl(Node* ConstDecl);
void dealBType(Node* Btype);
void dealConstDef(Node* ConstDef);
void dealConstInitVal(Node* ConstInitVal);
void dealVarDecl(Node* VarDecl);
void dealVarDef(Node* VarDef);
void dealInitVal(Node* InitVal);
void dealFuncDef(Node* FuncDef);
void dealMainFuncDef(Node* MainFuncDef);
void dealFuncType(Node* FuncType);
void dealFuncFParams(Node* FuncFParams);
void dealFuncFParam(Node* FuncFParam);
void dealBlock(Node* Block);
void dealBlockItem(Node* BlockItem);
void dealStmt(Node* Stmt);
void dealLValStmt(Node* LValStmt);
void dealEmptyStmt(Node* EmptyStmt);
void dealBlockStmt(Node* BlockStmt);
void dealIfStmt(Node* IfStmt);
void dealForsStmt(Node* ForsStmt);
void dealBreakStmt(Node* BreakStmt);
void dealContinueStmt(Node* ContinueStmt);
void dealReturnStmt(Node* ReturnStmt);
void dealPrintfStmt(Node* PrintfStmt);
void dealForStmt(Node* ForStmt);
void dealExp(Node* Exp);
void dealCond(Node* Cond);
void dealLVal(Node* LVal);
void dealPrimaryExp(Node* PrimaryExp);
void dealNumber(Node* Number);
void dealUnaryExp(Node* UnaryExp);
void dealUnaryOp(Node* UnaryOp);
void dealFuncRParams(Node* FuncRParams);
void dealMulExp(Node* MulExp);
void dealAddExp(Node* AddExp);
void dealRelExp(Node* RelExp);
void dealEqExp(Node* EqExp);
void dealLAndExp(Node* LAndExp);
void dealLOrExp(Node* LOrExp);
void dealConstExp(Node* ConstExp);
//chooseType.c
int hasContent(int Type);

bool isDecl();
bool isFuncDef();
bool isMainFuncDef();

bool isConstDecl();
bool isVarDecl();

bool isStmt();
bool isMulOp();
bool isAddOp();
bool isRelOp();
bool isEqOp();
bool isExp();
bool isConstExp();
bool isCond();

bool isUnaryOp();
bool isPrimaryExp();
bool isFuncUsed();
bool isFuncRParams();

bool isLValStmt();
bool isEmptyStmt();
bool isBlockStmt();
bool isIfStmt();
bool isForsStmt();
bool isBreakStmt();
bool isContinueStmt();
bool isReturnStmt();
bool isPrintfStmt();

#endif