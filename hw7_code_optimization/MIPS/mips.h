#ifndef MIPS_H
#define MIPS_H

enum MIPS_OPCODE {  // MIPS 指令集
    // 加减乘除取余
    MIPS__ADD,              // 符号加           add   rd, rs, rt
    MIPS__ADDU,             // 无符号加         addu  rd, rs, rt
    MIPS__ADDI,             // 符号加立即数     addi  rd, rs, imm
    MIPS__ADDIU,            // 无符号加立即数   addiu rd, rs, imm
    MIPS__SUB,              // 符号减           sub   rd, rs, rt
    MIPS__SUBU,             // 无符号减         subu  rd, rs, rt
    MIPS__MULT,             // 符号乘           mult  rs, rt
    MIPS__DIV,              // 符号除           div   rs, rt
    MIPS__MFHI,             // 读HI寄存器       mfhi  rd
    MIPS__MFLO,             // 读LO寄存器       mflo  rd
    // 分支
    MIPS__BEQ,              // 相等时转移       beq   rs, rt, offset[label]
    MIPS__BNE,              // 不等于时转移     bne   rs, rt, offset[label]
    MIPS__BGEZ,             // 大于等于0时转移  bgez  rs, offset[label]
    MIPS__BGTZ,             // 大于0时转移      bgtz  rs, offset[label]
    MIPS__BLEZ,             // 小于等于0时转移  blez  rs, offset[label]
    MIPS__BLTZ,             // 小于0时转移      bltz  rs, offset[label]
    // 比较
    MIPS__SLT,              // 小于时置1        slt   rd, rs, rt
    MIPS__SLTI,             // 小于立即数时置1  slti  rd, rs, imm
    MIPS__SEQ,      //(伪指令) 等于时置1        seq   rd, rs, rt(imm)
    MIPS__SNE,      //(伪指令) 不等于时置1      sne   rd, rs, rt(imm)
    MIPS__SLE,      //(伪指令) 小于等于时置1    sle   rd, rs, rt(imm)
    MIPS__SGT,      //(伪指令) 大于时置1        sgt   rd, rs, rt(imm)
    MIPS__SGE,      //(伪指令) 大于等于时置1    sge   rd, rs, rt(imm)
    // 内存
    MIPS__LW,               // 加载字           lw    rt, offset(base[rs])
    MIPS__SW,               // 存储字           sw    rt, offset(base[rs])
    // 跳转
    MIPS__J,                // 跳转             j     target[label]
    MIPS__JAL,              // 跳转并链接       jal   target[label]
    MIPS__JR,               // 跳转至寄存器     jr    rs
    // 位运算
    MIPS__SLL,              // 逻辑右移         sll   rd, rt, s
    MIPS__SRL,              // 逻辑右移         srl   rd, rt, s
    // 逻辑运算
    MIPS__ORI,              // 或立即数         ori   rd, rs, imm
    // 其他
    MIPS__LA,       //(伪指令) 加载地址         la    rs, label
    MIPS__LI,       //(伪指令) 加载32位立即数   li    rs, imm(32)
    MIPS__MOVE,     //(伪指令) 寄存器间拷贝     move  rd, rs
    MIPS__SYSCALL,          // 系统调用         syscall
    MIPS__LABEL,            // 标签             label:
};

enum MIPS_REGISTER {    // MIPS寄存器
    $zero,
    $at,
    $v0, $v1,
    $a0, $a1, $a2, $a3,
    $t0, $t1, $t2, $t3, $t4, $t5, $t6, $t7,
    $s0, $s1, $s2, $s3, $s4, $s5, $s6, $s7,
    $t8, $t9,
    $k0, $k1,
    $gp, $sp, $fp, $ra
};


#define MIPSINS_NO_rs -1
#define MIPSINS_NO_rt -1
#define MIPSINS_NO_rd -1
#define MIPSINS_NO_imm -1   // 实际上不看这个
#define MIPSINS_NO_offset -1
#define MIPSINS_NO_s -1
typedef struct MIPSInstruction MIPSInstruction;
struct MIPSInstruction {   
    int opCode;
    int rs;
    int rt;      // 可能存结果
    int rd;      // 可能存结果
    int imm;     // 立即数
    int offset;  // 偏移
    int s;       // sll srl指令
    char label[192]; // 跳转和la指令
};

typedef struct MIPSBasicBlock MIPSBasicBlock;
struct MIPSBasicBlock {   
    MidEndBasicBlock* midEndBlock;  // 对应中端的哪一个基本块

    MIPSInstruction** instructions;
    int instructionsSize;
    int instructionsCapacity;
};

#define ON_STACK -1
#define VIRTREG_NO_USED -2
typedef struct VirtReg VirtReg;
struct VirtReg {    // 虚拟寄存器
    int virtRegNum;     // 虚拟寄存器编号
    int physRegNum;     // mips中寄存器编号(-1在栈上)
    int offset;         // 在栈上时的偏移
    int leftCall;       // 剩余的使用次数
    int isInLoop;       // 在循环中不能用完就释放(要放在栈上?)

    int isConst;        // 用于数组参数的情况(这时是不能改变的值)
};

#define FREEREGSIZE 24
#define PHYSREG_NO_USED -1
typedef struct PhysReg PhysReg;
struct PhysReg {    // 物理寄存器
    int physRegNum;     // 物理寄存器编号
    int virtRegNum;     // 正在使用该物理寄存器的虚拟寄存器编号(-1无在用)
};


#define MIPS_WORD 4
typedef struct MIPSFunc MIPSFunc;
struct MIPSFunc {   
    char funcName[128];
    int funcAramsSize;

    MIPSBasicBlock** basicBlocks;
    int basicBlocksSize;    // 实际上可以知道上限，故不需要容量

    VirtReg** virtRegs;     // 函数内虚拟寄存器使用情况
    int virtRegsSize;       // 实际上是可知的

    int funcHeadSize;
    MIPSInstruction** funcHead; // 函数序言(大小为已知的3)
    MIPSInstruction** funcTail; // 函数尾声(大小为已知的4)

    int spillOffset;        // 栈帧偏移量
    int frameSize;          // 栈帧大小 ($ra保存在 fsize-4)
};

typedef struct MIPSText MIPSText;
struct MIPSText {    
    MIPSFunc** mipsFuncs;
    int mipsFuncsSize;

    PhysReg* physRegs[32];  // MIPS的32个物理寄存器
};


/*---------------------------------------------Data段和RoData段---------------------------------------------*/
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


typedef struct MIPSMoudle MIPSMoudle;
struct MIPSMoudle {
    // Data 和 RoData 段不需要容量，因为各个变量数量上限均为已知的
    MIPSData* Data;         // data段   (全局一般变量、静态变量)
    MIPSRoData* RoData;     // rodata段 (全局常量、字符串)
    MIPSText* Text;         // text段   (函数代码)
};


typedef struct PhysRegQueue PhysRegQueue;
struct PhysRegQueue {   // 寄存器队列(分为空闲和占用) 结构： tail <--> reg1 <--> reg2 ... <--> head (其中头和尾为虚拟节点，不是寄存器)
    struct Link {
        int PhysRegNum;
        struct Link* next;
        struct Link* last;
    };
    int size;
    struct Link* head;
    struct Link* tail;
};

/*------------------------------------------ 变量分析使用到的模型 ------------------------------------------*/
typedef struct AnalysisInstruction AnalysisInstruction;
struct AnalysisInstruction {
    int* In;
    int InSize;
    int* Out;
    int OutSize;
    int* Def;
    int DefSize;
    int* Use;
    int UseSize;
};


typedef struct AnalysisBaiscBlock AnalysisBaiscBlock;
struct AnalysisBaiscBlock {
    AnalysisInstruction** instructions;
    int instructionsSize;

    int* In;
    int InSize;
    int* Out;
    int OutSize;
    int* Def;
    int DefSize;
    int* Use;
    int UseSize;
};

typedef struct ConflictGraph ConflictGraph;
struct ConflictGraph {  // 冲突图
    int* colors;
    int unColorsCount;
    int* flags;
    int** matrix;   // 用邻接矩阵存储
    int matrixSize;

    int* allocaStack;
    int allocaTop;
    int* unAllocaStack;
    int unAllocaTop;
};


typedef struct AnalysisFunc AnalysisFunc;
struct AnalysisFunc {
    AnalysisBaiscBlock** analysisBlocks;
    int analysisBlocksSize;

    ConflictGraph* conflictGraph;
};


typedef struct AnalysisMoudle AnalysisMoudle;
struct AnalysisMoudle {
    AnalysisFunc** analysisFuncs;
    int analysisFuncsSize;
};




//mips.c
void Mips();
void fprintfMIPS();
void fprintfMipsFunc(int funcIdx);
void fprintfRegVirt(int funcIdx);
void freeMIPS();


//mipsTools.c
void initialMipsMoudle();
void initialData();
void initialRoData();
MIPSVar* newMIPSVar(char* varName, int varSize, int* value, int isAllZero);
char* LLVMStringConstToMIPSStrConst(char* LLVMString, int LLVMStringSize);
void initialText();
void initialMipsBasicBlock(int funcIdx);
int initialVirtReg(int funcIdx);
void initialAramsOffset(int funcIdx);
MIPSInstruction* newMipsInstruction(int opCode, int rs, int rt, int rd, int imm, int offset, int s, char* label);
void addMipsInstructionToMipsBasicBlock(MIPSBasicBlock* block, MIPSInstruction* ins);


//toString.c
char* MIPSVarToString(MIPSVar* var);
char* MIPSStrConstToString(MIPSStrConst* str);
char* MIPSInstructionToString(MIPSInstruction* ins);
void calculateInsToString(MIPSInstruction* ins, char* string);
void branchInsToString(MIPSInstruction* ins, char* string);
void cmpInsToString(MIPSInstruction* ins, char* string);
void memInsToString(MIPSInstruction* ins, char* string);
void jumpInsToString(MIPSInstruction* ins, char* string);
void bitInsToString(MIPSInstruction* ins, char* string);
void logicInsToString(MIPSInstruction* ins, char* string);
void otherInsToString(MIPSInstruction* ins, char* string);


//MIPSGenerate.c
void MIPSGenerate();
void mipsFuncHeadGenerate();
void mipsFuncTailGenerate();
void mainFuncTailGenerate();
void LLVMInsToMIPSIns(Instruction* ins);
void calculateInsToMipsIns(Instruction* ins);
void icmpInsToMipsIns(Instruction* ins);
void callInsToMipsIns(Instruction* ins);
void declareInsToMipsIns(Instruction* ins);
void memInsToMipsIns(Instruction* ins);
void getElementptrInsToMipsIns(Instruction* ins);
void brInsToMipsIns(Instruction* ins);
void retInsToMipsIns(Instruction* ins);
void zextInsToMipsIns(Instruction* ins);
int allocaOffset(int size);
void MovesToMipsIns(int dst, int srcSource, int srcIndex);


//physRegAllcoa.c
int getPhysRegNum(int virtRegNum, int needLoad, int offset);
int allocaPhysReg(int virtRegNum, int needLoad, int offset);
void flushWastedReg(int virtRegNum);
int getRestoreRegs(int* restoreRegs);
void initialPhysRegsAndQueue();
void inititalRegQueue();
void addRegToHead(PhysRegQueue* queue, struct Link* reg);
void addRegToTail(PhysRegQueue* queue, struct Link* reg);
struct Link* delRegFromQueue(PhysRegQueue* queue, int regNum);
void freePhysRegQueue(PhysRegQueue** queue);


// varAnalysis.c
void initialAnalysisMoudle();
void initialAnalysisFunc(int FuncIdx);
void freeAnalysisMoudle();
void freeAnalysisFunc(int FuncIdx);
void manageUseAndDef(int funcIdx);
void blockAnalysis(int funcIdx);
void insAnalysis(int funcIdx, int BlockIdx);
void getConflictGraph(int FuncIdx);
void simplifyConflictGraph(int FuncIdx);
void paintReg(int FuncIdx);
void rewriteIR(int funcIdx);
void fprintfVarAnalysis();

#endif