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
    int type;                           // node的类型
    char TkCode[MAXNODECODESIZE];       // node为叶节点时对应token的类型码
    char content[MAXNODESIZE];          // node的内容：非叶节点时为语法成分、叶节点时为token的名字
    Node* father;                       // node的父节点
    Node** children;                    // node的子节点的指针
    int childCount;                     // node的子节点数量
    bool ndError;                       // node是否有错
    int ndTkIdx;                        // node对应的token的idx
    int locate[2];                      // 若为局部变量Def结点，则有对应的二维坐标
};

//parser.c
void Parser();
void traverse(Node* node);
void fprintfParser();
bool needPrintf(Node* node);
void freeNodes(Node* node);
void freeParser();

//dealTool.c
Node* initialNode(int Type, char* NdContent, Node* Father, char* TkCode);
void setFather(Node* son, Node* father);
void eliminateTree(Node* head, Node* nodes[], int nodeSum);

//chooseType.c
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