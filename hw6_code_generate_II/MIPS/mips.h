#ifndef MIPS_H
#define MIPS_H


// 用来处理data段
#define MAXMIPSVARNAMESIZE 128
typedef struct MIPSVar MIPSVar;
struct MIPSVar {
    char varName[MAXMIPSVARNAMESIZE];   // 变量名
    int varSize;                        // 大小(变量为1)
    int* value;                         // 值
    int isAllZero;                      // 是否全部为0
};

#define MAXMIPSSTRCONSTNAMESIZE 16
typedef struct MIPSStrConst MIPSStrConst;
struct MIPSStrConst {
    char strConstName[MAXMIPSSTRCONSTNAMESIZE];     // 字符串名(32就够，因为全是.str.%d形式)
    char* strConstContent;                          // 字符串本体(需进行转换)
};

typedef struct MIPSData MIPSData;
struct MIPSData {   
    // 全局变量
    MIPSVar** globalVars;
    int globalVarsSize;
    // 全局数组
    MIPSVar** globalArrayVars;
    int globalArrayVarsSize;
    // 静态变量
    MIPSVar** staticVars;
    int staticVarsSize;
    // 静态数组
    MIPSVar** staticArrayVars;
    int staticArrayVarsSize;
};


typedef struct MIPSRoData MIPSRoData;
struct MIPSRoData {   
    // 全局常量
    MIPSVar** globalConstVars;
    int globalConstVarsSize;
    // 常量数组
    MIPSVar** globalConstArrayVars;
    int globalConstArrayVarsSize;
    // 字符串常量
    MIPSStrConst** strConsts;
    int strConstsSize;      
};


typedef struct MIPSText MIPSText;
struct MIPSText {   
    
};

typedef struct MIPSMoudle MIPSMoudle;
struct MIPSMoudle {
    // Data 和 RoData 段不需要容量，因为各个变量数量上限均为已知的
    MIPSData* Data;         // data段   (全局一般变量、静态变量)
    MIPSRoData* RoData;     // rodata段 (全局常量、字符串)
    MIPSText* Text;         // text段   (函数代码)
};


//mips.c
void Mips();
void fprintfMIPS();
void freeMIPS();


//mipsTools.c
void initialMipsMoudle();
void initialData();
void initialRoData();
void initialText();
MIPSVar* newMIPSVar(char* varName, int varSize, int* value, int isAllZero);
char* LLVMStringConstToMIPSStrConst(char* LLVMString, int LLVMStringSize);


//toString.c
char* MIPSVarToString(MIPSVar* var);
char* MIPSStrConstToString(MIPSStrConst* str);

#endif