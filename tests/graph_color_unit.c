#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include "global.h"
#include "MIPS/graphColor.h"

#define CHECK(cond) do { if (!(cond)) { \
    fprintf(stderr, "graph fixture failed at line %d: %s\n", __LINE__, #cond); \
    exit(1); } } while (0)
#define COLOR(r) (UINT32_C(1) << (r))

static InterferenceGraph *graph(int n) {
    int ids[80];
    CHECK(n >= 0 && n <= 80);
    for (int i = 0; i < n; ++i) ids[i] = 2*i + 3; /* sparse, nonzero virtual IDs */
    InterferenceGraph *g = newInterferenceGraph(2*n+4, ids, n);
    CHECK(g);
    return g;
}

static void edge(InterferenceGraph *g, int a, int b) {
    CHECK(addInterferenceEdge(g, g->virtualIds[a], g->virtualIds[b]));
}

static void complete(InterferenceGraph *g) {
    for (int a = 0; a < g->vertexCount; ++a)
        for (int b = a+1; b < g->vertexCount; ++b) edge(g, a, b);
}

static GraphColoring *paint(InterferenceGraph *g, uint32_t palette, int expectedSpills) {
    GraphColoring *c = colorInterferenceGraph(g, palette);
    CHECK(c && verifyGraphColoring(g, c) && c->spillCount == expectedSpills);
    return c;
}

static void emptyAndIsolated(void) {
    InterferenceGraph *g = graph(0);
    GraphColoring *c = paint(g, 0, 0);
    freeGraphColoring(c); freeInterferenceGraph(g);
    g = graph(4);
    c = paint(g, COLOR($t0), 0);
    for (int v = 0; v < g->vertexCount; ++v) CHECK(c->physical[v] == $t0);
    CHECK(!colorInterferenceGraph(g, COLOR($ra)));
    freeGraphColoring(c); freeInterferenceGraph(g);
}

static void optimisticCycle(void) {
    InterferenceGraph *g = graph(4);
    edge(g,0,1); edge(g,1,2); edge(g,2,3); edge(g,3,0);
    edge(g,0,1); edge(g,1,0); edge(g,2,2);
    CHECK(g->edgeCount == 4 && g->degree[2] == 2);
    CHECK(interferenceAdjacent(g,3,5) && interferenceAdjacent(g,5,3));
    CHECK(!interferenceAdjacent(g,3,3) && !addInterferenceEdge(g,3,0));
    GraphColoring *c = paint(g, COLOR($t0)|COLOR($t1), 0);
    CHECK(c->potentialSpillCount >= 1); /* degree=2 everywhere, but graph is bipartite */
    CHECK(c->physical[0] == c->physical[2] && c->physical[1] == c->physical[3]);
    GraphColoring *again = paint(g, c->palette, 0);
    CHECK(!memcmp(c->physical, again->physical, 4*sizeof(int)));
    CHECK(!memcmp(c->simplifyOrder, again->simplifyOrder, 4*sizeof(int)));
    c->physical[0] = c->physical[1];
    CHECK(!verifyGraphColoring(g,c)); /* verifier rejects an actual clash */
    freeGraphColoring(c); freeGraphColoring(again); freeInterferenceGraph(g);
}

static void forcedSpill(void) {
    InterferenceGraph *g = graph(17); complete(g);
    CHECK(g->edgeCount == 136);
    GraphColoring *c = paint(g, GRAPH_DEFAULT_PALETTE, 1);
    CHECK(c->potentialSpillCount == 1 && c->physical[0] == GRAPH_SPILLED);
    freeGraphColoring(c); freeInterferenceGraph(g);
}

static void callClass(void) {
    InterferenceGraph *g = graph(9); complete(g);
    for (int v = 0; v < 9; ++v) g->liveAcrossCall[v] = 1;
    GraphColoring *c = paint(g, GRAPH_DEFAULT_PALETTE, 1);
    for (int v = 0; v < 9; ++v)
        CHECK(c->physical[v] == GRAPH_SPILLED || (c->physical[v] >= $s0 && c->physical[v] <= $s7));
    freeGraphColoring(c);
    c = paint(g, COLOR($t0), 9); /* no legal color for any live-through-call value */
    freeGraphColoring(c); freeInterferenceGraph(g);
}

static void wideBitset(void) {
    InterferenceGraph *g = graph(70);
    edge(g,0,69); edge(g,63,64); edge(g,64,69);
    CHECK(g->rowWords == 2 && g->edgeCount == 3);
    CHECK(interferenceAdjacentIndex(g,69,0) && interferenceAdjacentIndex(g,63,64));
    CHECK(!interferenceAdjacentIndex(g,0,64));
    GraphColoring *c = paint(g, COLOR($t0)|COLOR($t1), 0);
    freeGraphColoring(c); freeInterferenceGraph(g);
}

/* Construct small real backend IR/liveness pairs for exact edge sets. */
static Instruction ins(int opcode, int count, ...) {
    Instruction i = {0};
    i.opCode = opcode; i.valuesSize = count; i.modifier = INS_NO_MODIFIER;
    va_list args; va_start(args,count);
    for (int n = 0; n < count; ++n) {
        i.value_Source[n] = va_arg(args,int); i.value_Index[n] = va_arg(args,int);
    }
    va_end(args);
    return i;
}

typedef struct Fixture {
    MIPSFunc f;
    MIPSBasicBlock mips[4], *ptrs[4];
    MidEndBasicBlock blocks[4];
    Instruction *instructions[4][12];
} Fixture;

static void init(Fixture *x) {
    memset(x,0,sizeof(*x)); strcpy(x->f.funcName,"graph_fixture");
    x->f.virtRegsSize = 100; x->f.basicBlocks = x->ptrs;
}

static void block(Fixture *x, int label, int count, ...) {
    int b = x->f.basicBlocksSize++;
    CHECK(b < 4 && count <= 12);
    x->ptrs[b] = &x->mips[b]; x->mips[b].midEndBlock = &x->blocks[b];
    x->blocks[b].labelNum = label; x->blocks[b].instructionsSize = count;
    x->blocks[b].instructions = x->instructions[b];
    va_list args; va_start(args,count);
    for (int j = 0; j < count; ++j) x->instructions[b][j] = va_arg(args,Instruction *);
    va_end(args);
}

static InterferenceGraph *fromIR(Fixture *x, int phi) {
    LiveFunction *l = analyzeLiveness(&x->f,phi); CHECK(l);
    InterferenceGraph *g = buildInterferenceGraph(&x->f,l); CHECK(g);
    freeLiveness(l); return g;
}

static void callAndStackIR(void) {
    Fixture x; init(&x); x.f.funcAramsSize = 1;
    Instruction alloca = ins(LLVM__ALLOCA,1,SOURCE_LOCAL,2);
    Instruction store = ins(LLVM__STORE,2,SOURCE_LOCAL,0,SOURCE_LOCAL,2);
    Instruction load = ins(LLVM__LOAD,2,SOURCE_LOCAL,3,SOURCE_LOCAL,2);
    Instruction call = ins(LLVM__CALL,3,SOURCE_LOCAL,4,SOURCE_FUNCTION,0,SOURCE_LOCAL,3);
    call.type_Type[0] = LLVM__I32;
    Instruction add = ins(LLVM__ADD,3,SOURCE_LOCAL,5,SOURCE_LOCAL,0,SOURCE_LOCAL,4);
    Instruction ret = ins(LLVM__RET,1,SOURCE_LOCAL,5);
    block(&x,-1,6,&alloca,&store,&load,&call,&add,&ret);
    InterferenceGraph *g = fromIR(&x,0);
    CHECK(g->vertexCount == 4 && g->edgeCount == 5 && g->indexById[2] == -1);
    CHECK(interferenceAdjacent(g,0,3) && interferenceAdjacent(g,0,4));
    CHECK(interferenceAdjacent(g,3,4) && interferenceAdjacent(g,0,5) && interferenceAdjacent(g,4,5));
    CHECK(!interferenceAdjacent(g,3,5));
    CHECK(g->liveAcrossCall[g->indexById[0]]);
    CHECK(!g->liveAcrossCall[g->indexById[3]] && !g->liveAcrossCall[g->indexById[4]]);
    GraphColoring *c = paint(g,GRAPH_DEFAULT_PALETTE,0);
    CHECK(c->physical[g->indexById[0]] >= $s0 && c->physical[g->indexById[0]] <= $s7);
    freeGraphColoring(c); freeInterferenceGraph(g);
}

static void phiEdgesIR(void) {
    Fixture x; init(&x); x.f.funcAramsSize = 3;
    Instruction br = ins(LLVM__BR,3,SOURCE_LOCAL,0,SOURCE_LABEL,20,SOURCE_LABEL,30);
    br.modifier = 2;
    int sources[] = {SOURCE_LOCAL,SOURCE_LOCAL,SOURCE_LABEL,SOURCE_LOCAL,SOURCE_LOCAL,SOURCE_LABEL};
    int values[] = {10,1,20,11,2,30};
    memcpy(br.value_Source+3,sources,sizeof(sources)); memcpy(br.value_Index+3,values,sizeof(values));
    Instruction p1 = ins(LLVM__PHI,1,SOURCE_LOCAL,10), p2 = ins(LLVM__PHI,1,SOURCE_LOCAL,11);
    Instruction r1 = ins(LLVM__RET,1,SOURCE_LOCAL,10), r2 = ins(LLVM__RET,1,SOURCE_LOCAL,11);
    block(&x,-1,1,&br); block(&x,20,2,&p1,&r1); block(&x,30,2,&p2,&r2);
    InterferenceGraph *g = fromIR(&x,1);
    CHECK(g->vertexCount == 5 && g->edgeCount == 3);
    CHECK(interferenceAdjacent(g,0,1) && interferenceAdjacent(g,0,2) && interferenceAdjacent(g,1,2));
    CHECK(g->degree[g->indexById[10]] == 0 && g->degree[g->indexById[11]] == 0);
    GraphColoring *c = paint(g,COLOR($t0)|COLOR($t1)|COLOR($t2),0);
    freeGraphColoring(c); freeInterferenceGraph(g);
}

int main(void) {
    emptyAndIsolated(); optimisticCycle(); forcedSpill(); callClass(); wideBitset();
    callAndStackIR(); phiEdgesIR();
    puts("7 graph-coloring fixtures passed (including exact IR graph edges, pressure, optimistic coloring and call constraints)");
    return 0;
}
