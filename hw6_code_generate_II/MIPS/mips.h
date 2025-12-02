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
    int globalVarsCapacity;
    // 全局数组
    MIPSVar** globalArrayVars;
    int globalArrayVarsSize;
    int globalArrayVarsCapacity;
    // 静态变量
    MIPSVar** staticVars;
    int staticVarsSize;
    int staticVarsCapacity;
    // 静态数组
    MIPSVar** staticArrayVars;
    int staticArrayVarsSize;
    int staticArrayVarsCapacity;
};


typedef struct MIPSRoData MIPSRoData;
struct MIPSRoData {   
    // 全局常量
    MIPSVar** globalConstVars;
    int globalConstVarsSize;
    int globalConstVarsCapacity;
    // 常量数组
    MIPSVar** globalConstArrayVars;
    int globalConstArrayVarsSize;
    int globalConstArrayVarsCapacity;
    // 字符串常量
    MIPSStrConst** strConsts;
    int strConstsSize;      // 不需要容量，因为字符串数量是已知的
};


typedef struct MIPSText MIPSText;
struct MIPSText {   
    
};

typedef struct MIPSMoudle MIPSMoudle;
struct MIPSMoudle {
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
void addMIPSVar(MIPSVar* var, MIPSVar** target, int* targetSize, int* targetCapacity);

#endif