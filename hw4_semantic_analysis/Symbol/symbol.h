#ifndef SYMBOL_H
#define SYMBOL_H

enum symbolType{
    CONSTINT,       //0 int型常量
    CONSTINTARRAY,  //1 int型常量数组
    STATICINT,      //2 int型静态变量
    INT,            //3 int型变量
    INTARRAY,       //4 int型变量数组
    STATICINTARRAY, //5 int型静态变量数组
    VOIDFUNC,       //6 void型函数
    INTFUNC         //7 int型函数
};

#define MAXNOTATIONTYPENAMESIZE 20
#define MAXNOTATIONNAMESIZE 20

typedef struct Notation Notation;
struct Notation {
    int type;
    char typeName[MAXNOTATIONTYPENAMESIZE];
    char* name[MAXNOTATIONNAMESIZE];
    //后续会有其他属性
};

#define NONEXTSAMELEVEL -1
#define NOLASTSAMELEVEL -2
#define UNKNOWN -3

typedef struct SymbolTable SymbolTable;
struct SymbolTable {
    int nowLevel;
    int nextSameLevel;
    int lastSameLevel;
    Notation** notations; //符号本体
    int notationsCount;
    int notationsCapacity; //当前已分配容量
};

#define INBLOCK 1
#define OUTBLOCK 2

//symbol.c
void Symbol();
void fprintfSymbol();
void initialSerial0();

//processTool.c
void initialSerial();
int getLastSameLevel();
void setNotation(int Type, char* TypeName, char* Name);
bool hasSameNameNotationSameSerial(char* Name);
int isNotationDefinded(char* Name);
void undateLevel(int type);

#endif