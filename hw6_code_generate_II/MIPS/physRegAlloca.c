#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include"../global.h"

/* 可用于分配的寄存器：24个
 * $at $v1 $t0~$t9 $s0~$s7 $k0~$k1 $gp $fp */
const int regs[24] = {$t0,$t1,$t2,$t3,$t4,$t5,$t6,$t7,$s0,$s1,$s2,$s3,$s4,$s5,$s6,$s7,$t8,$t9,$k0,$k1,$v1,$gp,$fp,$at};

PhysRegQueue* freeQueue = NULL, *busyQueue = NULL;

int getPhysReg(int virtRegNum) { // 空闲队列的方法(LRU)
    VirtReg* virtReg = mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->virtRegs[virtRegNum];
    int physRegNum;

    if (freeQueue->size != 0) { // 还有空闲的寄存器
        physRegNum = freeQueue->head->last->PhysRegNum;
        struct Link* reg = delRegFromQueue(freeQueue, physRegNum);
        addRegToHead(busyQueue, reg);
        
        PhysReg* physReg = mipsMoudle->Text->physRegs[physRegNum];
        virtReg->physRegNum = physRegNum; virtReg->leftCall--;
        physReg->virtRegNum = virtRegNum;   
    } else {    // 无空闲寄存器，选择最久没用的寄存器(LRU)
        physRegNum = busyQueue->tail->next->PhysRegNum;
        struct Link* oldestReg = delRegFromQueue(busyQueue, physRegNum);
        addRegToHead(busyQueue, oldestReg);

        PhysReg* physReg = mipsMoudle->Text->physRegs[physRegNum];

        // 处理被踢出的旧虚拟寄存器
        int oldVirtRegNum = physReg->virtRegNum;
        VirtReg* oldVirtReg = mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->virtRegs[oldVirtRegNum];
        oldVirtReg->physRegNum = ON_STACK; // 旧的虚拟寄存器入栈
        if (oldVirtReg->offset == 0) oldVirtReg->offset = allocaOffset(MIPS_WORD); // 分配栈空间
        // 生成 sw 指令: sw $physReg oldVirtReg->offset($sp)
        // TODO

        virtReg->physRegNum = physRegNum; virtReg->leftCall--;
        physReg->virtRegNum = virtRegNum;
    }

    if (virtReg->offset != 0) { // 要分配空间的寄存器若已在栈上，则需要 load
        // 生成 lw 指令: lw $physReg virtReg->offset($sp)
        // TODO
    }

    return physRegNum;
}

void flushWastedReg(int virtRegNum) {   // 虚拟寄存器生命周期结束、若使用物理寄存器，可以返回空闲队列
    VirtReg* virtReg = mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->virtRegs[virtRegNum];
    if (virtReg->physRegNum >= 0) {
        struct Link* reg = delRegFromQueue(busyQueue, virtReg->physRegNum);
        addRegToTail(freeQueue, reg);

        PhysReg* physReg = mipsMoudle->Text->physRegs[virtReg->physRegNum];
        physReg->virtRegNum = VIRTREG_NO_USED;
        virtReg->physRegNum = PHYSREG_NO_USED;
    }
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

    for(int i = 0; i < 24; i++) {   // 初始化空闲队列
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
