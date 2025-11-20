#ifndef SYMBOL_H
#define SYMBOL_H

enum symbolType{
    EMPTY,          //0 空（默认值）
    // 真实形式
    CONSTINT,       //1 int型常量
    CONSTINTARRAY,  //2 int型常量数组
    STATICINT,      //3 int型静态变量
    INT,            //4 int型变量
    INTARRAY,       //5 int型变量数组
    STATICINTARRAY, //6 int型静态变量数组
    VOIDFUNC,       //7 void型函数
    INTFUNC,        //8 int型函数

    // 下面是用来记录中间过程的
    VAR,            //9 变量
    FUNC,           //10 函数
    CONST,          //11 常量
    STATIC,         //12 静态
    ARRAY,          //13 数组
    VOID            //14 空型
};

#define MAXNOTATIONTYPENAMESIZE 20
#define MAXNOTATIONNAMESIZE 128

typedef struct Notation Notation;
struct Notation {
    int typeVal;                        // 符号类型值
    char type[MAXNOTATIONTYPENAMESIZE]; // 符号类型
    char name[MAXNOTATIONNAMESIZE];     // 符号名字
    //后续会有其他属性
    int funcFParamsCount;               // 若为函数，要存形参个数(形参类型存在ntMap里面了)
    int valueSize;                      // 一般变量为 1，数组可能不为 1
    int* value;                         // 变量值
    int isAllZero;                      // 是否为全零
};

#define MAXFUNCNAME 128

typedef struct FuncSymMap FuncSymMap;
struct FuncSymMap {
    char funcName[MAXFUNCNAME]; // 函数名
    Notation*** ntMap;          // 函数对应的符号表：一个元素为Ntation的二维数组
    int mapSize;                // 符号表深度
    int* mapColSize;            // 符号表每一行的深度         
    int nowDepth;               // 现在所在深度

    int mapCapacity;            // 符号表容量
    int* mapColCapacity;        // 符号表每一行容量
};

typedef struct SymbolTable SymbolTable;
struct SymbolTable {
    Notation** globalVars;       // 全局变量
    int globalVarSize;          // 全局变量个数
    Notation** functionDefs;     // 函数定义
    FuncSymMap** funcSymMap;    // 函数符号表(存局部变量)
    int functionDefSize;        // 函数定义个数
};

#define HASGLOBALVAR -4
#define GETINTFUNC -3
#define DONTHASFUNC -1

//symbol.c
void Symbol();
void fprintfSymbol();
void fprintfValues(Notation* nt);
void freeSymbol();
void freeNotation(Notation* notation);
void freeFuncSymMap(FuncSymMap* funcSymMap);

//processTool.c
void initialSymbolTable();
FuncSymMap* newFuncSymMap(char* FuncName);
Notation* newNotation(int TypeVal, char* Type, char* Name, int Size);
void undateMapSize();
void setGlobalVar(int TypeVal, char* Type, char* Name, int Size);
void setFunctionDef(int TypeVal, char* Type, char* Name);
void setLocalVar(int TypeVal, char* Type, char* Name, int Size);
bool canVarDefined(char* VarName);
int canVarUsed(char* VarName, int* where);
int hasFunc(char *FuncName);
int getFormatSignCount(char* str);

#endif