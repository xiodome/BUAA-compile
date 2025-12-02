#include<stdlib.h>
#include<string.h>
#include<stdio.h>

#include"../global.h"

/*--------------GLOBAL--------------*/
FILE* MIPS = NULL;
MIPSMoudle* mipsMoudle = NULL;

void Mips() {
    initialMipsMoudle();

    fclose(MIPS);
}

/*
 *D:\\Workspace\\github\\BUAA-compile\\hw6_code_generate_II\\Output\\
 */
void fprintfMIPS() {
    MIPS = fopen("D:\\Workspace\\github\\BUAA-compile\\hw6_code_generate_II\\Output\\mips.txt", "w");
}


void freeMIPS() {

}