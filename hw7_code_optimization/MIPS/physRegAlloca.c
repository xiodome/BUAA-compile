#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include"../global.h"



/* 可用于分配的寄存器：25个
 * $t0~$t9 $s0~$s7 $a1~$a3 $k0 $fp $gp $ra */
const int regs[FREEREGSIZE] = {$t0,$t1,$t2,$t3,$t4,$t5,$t6,$t7,$s0,$s1,$s2,$s3,$s4,$s5,$s6,$s7,$t8,$t9,$a1,$a2,$a3,$k0,$gp,$ra,$fp};

PhysRegQueue* freeQueue = NULL, *busyQueue = NULL;

int getPhysRegNum(int virtRegNum, int needLoad, int offset) { // 获取虚拟寄存器对应的物理寄存器
    VirtReg* virtReg = mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->virtRegs[virtRegNum];
    int physRegNum;
    if (virtReg->physRegNum >= 0) { // 已经分配过了且还在队列中(更新)
        physRegNum = virtReg->physRegNum;
        struct Link* reg = delRegFromQueue(busyQueue, physRegNum);
        addRegToHead(busyQueue, reg);

        if (offset == -1) { // 数组参数 lw一下
            MIPSInstruction* ins = 
                newMipsInstruction(MIPS__LW, $sp, physRegNum, MIPSINS_NO_rd, MIPSINS_NO_imm, virtReg->offset, MIPSINS_NO_s, NULL);
            addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], ins);
        }

    } else {
        if (offset == -1) offset = 0;
        physRegNum = allocaPhysReg(virtRegNum, needLoad, offset); // 没有或在栈上则分配
    }
    
    return physRegNum;
}

int allocaPhysReg(int virtRegNum, int needLoad, int offset) { // 空闲队列的方法(LRU)
    VirtReg* virtReg = mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->virtRegs[virtRegNum];
    int physRegNum;
    int wasLRUSpilled = virtReg->wasLRUSpilled;
    virtReg->wasLRUSpilled = 0;

    if (freeQueue->size != 0) { // 还有空闲的寄存器
        physRegNum = freeQueue->head->last->PhysRegNum;
        struct Link* reg = delRegFromQueue(freeQueue, physRegNum);
        addRegToHead(busyQueue, reg);
        
        PhysReg* physReg = mipsMoudle->Text->physRegs[physRegNum];
        virtReg->physRegNum = physRegNum;
        physReg->virtRegNum = virtRegNum;   
    } else {    // 无空闲寄存器，选择最久没用的寄存器(LRU)
        compilerMetrics.registerEvictions++;
        physRegNum = busyQueue->tail->next->PhysRegNum;
        struct Link* oldestReg = delRegFromQueue(busyQueue, physRegNum);
        addRegToHead(busyQueue, oldestReg);

        PhysReg* physReg = mipsMoudle->Text->physRegs[physRegNum];

        // 处理被踢出的旧虚拟寄存器
        int oldVirtRegNum = physReg->virtRegNum;
        VirtReg* oldVirtReg = mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->virtRegs[oldVirtRegNum];
        oldVirtReg->physRegNum = ON_STACK; // 旧的虚拟寄存器入栈
        if (oldVirtReg->offset == -1) oldVirtReg->offset = allocaOffset(MIPS_WORD); // 分配栈空间
        // 生成 sw 指令: sw $physReg oldVirtReg->offset($sp)
        oldVirtReg->wasLRUSpilled = 0;
        if (oldVirtReg->isConst !=  1) {
            oldVirtReg->wasLRUSpilled = 1;
            compilerMetrics.spillStores++; // Count the spill store emitted by LRU.
            MIPSInstruction* ins = 
                newMipsInstruction(MIPS__SW, $sp, physRegNum, MIPSINS_NO_rd, MIPSINS_NO_imm, oldVirtReg->offset + offset, MIPSINS_NO_s, NULL);
            addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], ins);
        }
        virtReg->physRegNum = physRegNum;
        physReg->virtRegNum = virtRegNum;
    }

    if (virtReg->offset != -1 && needLoad) {
        compilerMetrics.allocatorStackLoads++;
        if (wasLRUSpilled) compilerMetrics.spillReloads++; // 要分配空间的寄存器若已在栈上且要load，则需要 load
        // 生成 lw 指令: lw $physReg virtReg->offset($sp)
        MIPSInstruction* ins = 
            newMipsInstruction(MIPS__LW, $sp, physRegNum, MIPSINS_NO_rd, MIPSINS_NO_imm, virtReg->offset + offset, MIPSINS_NO_s, NULL);
        addMipsInstructionToMipsBasicBlock(mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx], ins);
    }

    return physRegNum;
}

void flushWastedReg(int virtRegNum) {   // 若虚拟寄存器生命周期结束、若使用物理寄存器，可以返回空闲队列
    VirtReg* virtReg = mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->virtRegs[virtRegNum];
    virtReg->leftCall--;

    if (virtReg->leftCall > 0) return; // || virtReg->isInLoop  
    // || (optimizationLevel_midend >= OPTIMIZATION_LEVEL_BASIC && virtReg->isInLoop && mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocks[mipsBlockIdx]->midEndBlock->isInLoop)

    if (virtReg->physRegNum >= 0) {
        struct Link* reg = delRegFromQueue(busyQueue, virtReg->physRegNum);
        addRegToTail(freeQueue, reg);

        PhysReg* physReg = mipsMoudle->Text->physRegs[virtReg->physRegNum];
        physReg->virtRegNum = VIRTREG_NO_USED;
        virtReg->physRegNum = PHYSREG_NO_USED;
    }
}

int getRestoreRegs(int* restoreRegs) {  
    int restoreRegsSize = busyQueue->size;
    struct Link* node = busyQueue->tail->next;
    for (int i = 0; i < restoreRegsSize; i++) {
        restoreRegs[i] = node->PhysRegNum;
        node = node->next;
    }
    return restoreRegsSize;
}

void initialPhysRegsAndQueue() {  // 初始化物理寄存器使用(翻译完一个函数时使用)
    for (int i = $zero; i <= $ra; i++)
        mipsMoudle->Text->physRegs[i]->virtRegNum = PHYSREG_NO_USED;

    // 释放队伍
    freePhysRegQueue(&freeQueue);
    freePhysRegQueue(&busyQueue);
    inititalRegQueue();
}

void inititalRegQueue() {
    freeQueue = malloc(sizeof(PhysRegQueue));
    busyQueue = malloc(sizeof(PhysRegQueue));
    struct Link* freeHead = malloc(sizeof(struct Link));
    struct Link* freeTail = malloc(sizeof(struct Link));
    struct Link* busyHead = malloc(sizeof(struct Link));
    struct Link* busyTail = malloc(sizeof(struct Link));
    freeHead->PhysRegNum = busyHead->PhysRegNum = 114;
    freeTail->PhysRegNum = busyTail->PhysRegNum = 514;

    busyHead->next = busyTail->last = NULL;
    busyHead->last = busyTail; busyTail->next = busyHead;
    busyQueue->head = busyHead; busyQueue->tail = busyTail; busyQueue->size = 0;

    freeHead->next = freeTail->last = NULL;
    freeHead->last = freeTail; freeTail->next = freeHead;    
    freeQueue->head = freeHead; freeQueue->tail = freeTail; freeQueue->size = 0;

    for(int i = 0; i < FREEREGSIZE; i++) {   // 初始化空闲队列
        struct Link* reg = malloc(sizeof(struct Link));
        reg->PhysRegNum = regs[i]; 
        addRegToHead(freeQueue, reg);
    }
}


void addRegToTail(PhysRegQueue* queue, struct Link* reg) { // 插入空闲reg时可用
    struct Link* tail = queue->tail;
    reg->next = tail->next;
    tail->next->last = reg;
    tail->next = reg;
    reg->last = tail;
    queue->size++;
}

void addRegToHead(PhysRegQueue* queue, struct Link* reg) { // 插入繁忙reg时可用
    struct Link* head = queue->head;
    reg->last = head->last;
    head->last->next = reg;
    head->last = reg;
    reg->next = head;
    queue->size++;
}

struct Link* delRegFromQueue(PhysRegQueue* queue, int regNum) { // 根据寄存器编号从队伍中删除
    struct Link* node = queue->tail;
    while(node->next != NULL && node->next != queue->head) {
        if (node->next->PhysRegNum == regNum) {
            struct Link* reg = node->next;
            node->next = reg->next;
            reg->next->last = node;
            reg->next = reg->last = NULL;
            queue->size--;
            return reg;
        }
        node = node->next;
    }
    printf("can't del reg! regNum:%d\n", regNum);
    return NULL;
}


void freePhysRegQueue(PhysRegQueue** queue) {
    if (*queue == NULL) return;
    struct Link* node = (*queue)->tail;
    while (node != NULL) {
        struct Link* next = node->next;
        free(node);
        node = next;
    }
    free(*queue);
    *queue = NULL;
}
