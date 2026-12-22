#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include "global.h"
#include "MIPS/liveness.h"

/* Independent hand-computed fixtures, including IDs spanning bitset words.
 * CHECK is active even in Release builds (unlike assert). */
#define CHECK(cond) do { if (!(cond)) { \
    fprintf(stderr, "liveness fixture failed at line %d: %s\n", __LINE__, #cond); \
    exit(1); } } while (0)

static Instruction ins(int opcode, int count, ...) {
    Instruction i = {0};
    i.opCode = opcode; i.valuesSize = count; i.modifier = INS_NO_MODIFIER;
    va_list args;
    va_start(args, count);
    for (int n = 0; n < count; ++n) {
        i.value_Source[n] = va_arg(args, int);
        i.value_Index[n] = va_arg(args, int);
    }
    va_end(args);
    return i;
}

static void exact(const LiveFunction *a, const uint64_t *set, int count, ...) {
    int actual = 0;
    for (int v = 0; v < a->registerLimit; ++v) actual += livenessContains(set, v);
    CHECK(actual == count);
    va_list args;
    va_start(args, count);
    for (int n = 0; n < count; ++n) CHECK(livenessContains(set, va_arg(args, int)));
    va_end(args);
}

typedef struct Fixture {
    MIPSFunc function;
    MIPSBasicBlock backend[8];
    MIPSBasicBlock *pointers[8];
    MidEndBasicBlock blocks[8];
    Instruction *instructions[8][12];
} Fixture;

static void init(Fixture *f) {
    memset(f, 0, sizeof(*f));
    strcpy(f->function.funcName, "fixture");
    f->function.virtRegsSize = 100;
    f->function.basicBlocks = f->pointers;
}

static void block(Fixture *f, int label, int count, ...) {
    int k = f->function.basicBlocksSize++;
    CHECK(k < 8 && count <= 12);
    f->pointers[k] = &f->backend[k];
    f->backend[k].midEndBlock = &f->blocks[k];
    f->blocks[k].labelNum = label;
    f->blocks[k].instructionsSize = count;
    f->blocks[k].instructions = f->instructions[k];
    va_list args;
    va_start(args, count);
    for (int n = 0; n < count; ++n) f->instructions[k][n] = va_arg(args, Instruction *);
    va_end(args);
}

static void straightLine(void) {
    Fixture f; init(&f);
    f.function.funcAramsSize = 1;
    Instruction first = ins(LLVM__ADD, 3, SOURCE_LOCAL,65, SOURCE_LOCAL,0, SOURCE_CONSTNUM,7);
    Instruction call = ins(LLVM__CALL, 3, SOURCE_LOCAL,66, SOURCE_FUNCTION,1, SOURCE_LOCAL,65);
    call.type_Type[0] = LLVM__I32;
    Instruction second = ins(LLVM__ADD,3,SOURCE_LOCAL,67,SOURCE_LOCAL,0,SOURCE_LOCAL,66);
    Instruction ret = ins(LLVM__RET,1,SOURCE_LOCAL,67);
    block(&f,-1,4,&first,&call,&second,&ret);
    LiveFunction *a = analyzeLiveness(&f.function, 0);
    CHECK(a && a->blockCount == 1);
    LiveBlock *b = &a->blocks[0];
    exact(a,b->use,1,0); exact(a,b->def,3,65,66,67);
    exact(a,b->in,1,0); exact(a,b->out,0);
    exact(a,b->instructions[0].out,2,0,65);
    exact(a,b->instructions[1].in,2,0,65); exact(a,b->instructions[1].out,2,0,66);
    exact(a,b->instructions[2].out,1,67); exact(a,b->instructions[3].out,0);
    freeLiveness(a);
}

static void conditionalPhi(void) {
    Fixture f; init(&f);
    f.function.funcAramsSize = 3;
    Instruction branch = ins(LLVM__BR,3,SOURCE_LOCAL,0,SOURCE_LABEL,20,SOURCE_LABEL,30);
    branch.modifier = 2;
    int sources[] = {SOURCE_LOCAL,SOURCE_LOCAL,SOURCE_LABEL,SOURCE_LOCAL,SOURCE_LOCAL,SOURCE_LABEL};
    int values[] = {10,1,20,11,2,30};
    memcpy(branch.value_Source + 3, sources, sizeof(sources));
    memcpy(branch.value_Index + 3, values, sizeof(values));
    Instruction phi1 = ins(LLVM__PHI,1,SOURCE_LOCAL,10), phi2 = ins(LLVM__PHI,1,SOURCE_LOCAL,11);
    Instruction ret1 = ins(LLVM__RET,1,SOURCE_LOCAL,10), ret2 = ins(LLVM__RET,1,SOURCE_LOCAL,11);
    block(&f,-1,1,&branch); block(&f,20,2,&phi1,&ret1); block(&f,30,2,&phi2,&ret2);
    LiveFunction *a = analyzeLiveness(&f.function, 1);
    CHECK(a && a->blocks[0].edgeCount == 2);
    LiveBlock *b = &a->blocks[0];
    exact(a,b->use,1,0); exact(a,b->def,0);
    exact(a,b->out,2,1,2); exact(a,b->in,3,0,1,2);
    exact(a,b->edges[0].use,1,1); exact(a,b->edges[1].use,1,2);
    exact(a,b->edges[0].phiDestinations,1,10); exact(a,b->edges[1].phiDestinations,1,11);
    exact(a,b->edges[0].live,1,1); exact(a,b->edges[1].live,1,2);
    exact(a,a->blocks[1].in,0); exact(a,a->blocks[2].in,0);
    freeLiveness(a);
    branch.value_Source[0] = SOURCE_CONSTNUM; branch.value_Index[0] = 1;
    a = analyzeLiveness(&f.function, 1);
    CHECK(a && a->blocks[0].edgeCount == 1 && !a->blocks[2].reachable);
    exact(a,a->blocks[0].in,1,1);
    freeLiveness(a);
    branch.value_Source[4] = -1; /* undefined incoming value emits no store */
    a = analyzeLiveness(&f.function, 1);
    CHECK(a); exact(a,a->blocks[0].in,0); exact(a,a->blocks[0].edges[0].phiDestinations,0);
    freeLiveness(a);
}

static void loopFixture(void) {
    Fixture f; init(&f);
    f.function.funcAramsSize = 2;
    Instruction enter = ins(LLVM__BR,1,SOURCE_LABEL,20);
    enter.modifier = 1; enter.value_Source[1] = SOURCE_LOCAL; enter.value_Index[1] = 10;
    enter.value_Source[2] = SOURCE_LOCAL; enter.value_Index[2] = 0;
    Instruction phi = ins(LLVM__PHI,1,SOURCE_LOCAL,10);
    Instruction cond = ins(LLVM__ICMP,3,SOURCE_LOCAL,11,SOURCE_LOCAL,10,SOURCE_CONSTNUM,100);
    Instruction branch = ins(LLVM__BR,3,SOURCE_LOCAL,11,SOURCE_LABEL,30,SOURCE_LABEL,40);
    Instruction step = ins(LLVM__ADD,3,SOURCE_LOCAL,12,SOURCE_LOCAL,10,SOURCE_LOCAL,1);
    Instruction back = ins(LLVM__BR,1,SOURCE_LABEL,20);
    back.modifier = 1; back.value_Source[1] = SOURCE_LOCAL; back.value_Index[1] = 10;
    back.value_Source[2] = SOURCE_LOCAL; back.value_Index[2] = 12;
    Instruction ret = ins(LLVM__RET,1,SOURCE_LOCAL,10);
    block(&f,-1,1,&enter); block(&f,20,3,&phi,&cond,&branch);
    block(&f,30,2,&step,&back); block(&f,40,1,&ret);
    LiveFunction *a = analyzeLiveness(&f.function, 1);
    CHECK(a && a->iterations > 1);
    exact(a,a->blocks[0].in,2,0,1); exact(a,a->blocks[0].out,2,0,1);
    exact(a,a->blocks[1].in,1,1); exact(a,a->blocks[1].out,2,1,10);
    exact(a,a->blocks[2].in,2,1,10); exact(a,a->blocks[2].out,2,1,12);
    exact(a,a->blocks[3].in,1,10); exact(a,a->blocks[3].out,0);
    exact(a,a->blocks[2].edges[0].use,1,12); exact(a,a->blocks[2].edges[0].live,2,1,12);
    freeLiveness(a);
}

static void memoryAndVoid(void) {
    Fixture f; init(&f);
    Instruction alloc = ins(LLVM__ALLOCA,1,SOURCE_LOCAL,2);
    Instruction store = ins(LLVM__STORE,2,SOURCE_LOCAL,0,SOURCE_LOCAL,2);
    Instruction load = ins(LLVM__LOAD,2,SOURCE_LOCAL,3,SOURCE_LOCAL,2);
    Instruction gep = ins(LLVM__GETELEMENTPTR,3,SOURCE_LOCAL,4,SOURCE_GLOBAL,0,SOURCE_LOCAL,3);
    Instruction call = ins(LLVM__CALL,4,SOURCE_LOCAL,99,SOURCE_DECLARE,0,SOURCE_LOCAL,3,SOURCE_LOCAL,4);
    call.type_Type[0] = LLVM__VOID;
    Instruction ret = ins(LLVM__RET,0);
    block(&f,-1,6,&alloc,&store,&load,&gep,&call,&ret);
    LiveFunction *a = analyzeLiveness(&f.function, 0);
    CHECK(a);
    exact(a,a->stackSlots,1,2);
    LiveBlock *b = &a->blocks[0];
    exact(a,b->in,1,0); exact(a,b->def,3,2,3,4);
    exact(a,b->instructions[1].use,2,0,2); exact(a,b->instructions[1].def,0);
    exact(a,b->instructions[2].use,1,2); exact(a,b->instructions[3].use,1,3);
    exact(a,b->instructions[4].use,2,3,4); exact(a,b->instructions[4].def,0);
    exact(a,b->instructions[4].out,0);
    freeLiveness(a);
}

int main(void) {
    straightLine(); conditionalPhi(); loopFixture(); memoryAndVoid();
    puts("4 liveness fixtures passed (6 scenarios including constant/undefined Phi edges)");
    return 0;
}
