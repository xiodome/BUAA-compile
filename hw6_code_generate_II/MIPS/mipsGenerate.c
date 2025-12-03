#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include"../global.h"

/*--------------GLOBAL--------------*/
int mipsFuncIdx = 0;

void MIPSGenerate() {   // 生成最终MIPS代码
    for (mipsFuncIdx = 0; mipsFuncIdx < mipsMoudle->Text->mipsFuncsSize; mipsFuncIdx++) {
        initialPhysRegsAndQueue();  // 初始化物理寄存器以及两个队列

        // 非main函数需要完成函数序言和函数尾声
        if (mipsFuncIdx != mipsMoudle->Text->mipsFuncsSize - 1) mipsFuncHeadGenerate();
        for(int j = 0; j < mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->basicBlocksSize; j++) {
            mipsBasicBlockGenerate();
        }
        if (mipsFuncIdx != mipsMoudle->Text->mipsFuncsSize - 1) mipsFuncTailGenerate();
    }
}


void mipsBasicBlockGenerate() {

}


void mipsFuncHeadGenerate() {

}


void mipsFuncTailGenerate() {
    
}


int allocaOffset(int size) { // 分配栈帧
    size = (size + 3) & ~3; // 对齐到 4 字节边界
    // 分配空间
    int offset = mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->spillOffset;
    mipsMoudle->Text->mipsFuncs[mipsFuncIdx]->spillOffset += size;
    return offset;  // 返回相对于 $sp 的偏移
}
