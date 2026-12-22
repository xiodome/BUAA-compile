#include <stdio.h>
#include <stdlib.h>
#include "../global.h"
#include "interference.h"

InterferenceGraph *newInterferenceGraph(int registerLimit, const int *ids, int count) {
    if (registerLimit < 0 || count < 0 || count > registerLimit || (count && !ids)) return NULL;
    for (int k = 0; k < count; ++k)
        if (ids[k] < 0 || ids[k] >= registerLimit || (k && ids[k] <= ids[k-1])) return NULL;
    InterferenceGraph *g = calloc(1, sizeof(*g));
    if (!g) return NULL;
    g->registerLimit = registerLimit;
    g->vertexCount = count;
    g->rowWords = ((size_t)count + 63) / 64;
    if (registerLimit) {
        g->indexById = calloc((size_t)registerLimit, sizeof(int));
        if (!g->indexById) goto fail;
        for (int id = 0; id < registerLimit; ++id) g->indexById[id] = -1;
    }
    if (count) {
        if (g->rowWords > SIZE_MAX / sizeof(uint64_t) / (size_t)count) goto fail;
        g->virtualIds = calloc((size_t)count, sizeof(int));
        g->degree = calloc((size_t)count, sizeof(int));
        g->liveAcrossCall = calloc((size_t)count, sizeof(unsigned char));
        g->adjacency = calloc((size_t)count * g->rowWords, sizeof(uint64_t));
        if (!g->virtualIds || !g->degree || !g->liveAcrossCall || !g->adjacency) goto fail;
        for (int k = 0; k < count; ++k) {
            g->virtualIds[k] = ids[k];
            g->indexById[ids[k]] = k;
        }
    }
    return g;
fail:
    freeInterferenceGraph(g);
    return NULL;
}

void freeInterferenceGraph(InterferenceGraph *g) {
    if (!g) return;
    free(g->virtualIds); free(g->indexById); free(g->degree);
    free(g->liveAcrossCall); free(g->adjacency); free(g);
}

int interferenceAdjacentIndex(const InterferenceGraph *g, int a, int b) {
    if (a < 0 || b < 0 || a >= g->vertexCount || b >= g->vertexCount) return 0;
    return (g->adjacency[(size_t)a * g->rowWords + b / 64] >> (b % 64)) & UINT64_C(1);
}

static void connect(InterferenceGraph *g, int a, int b) {
    if (a == b || interferenceAdjacentIndex(g, a, b)) return;
    g->adjacency[(size_t)a * g->rowWords + b / 64] |= UINT64_C(1) << (b % 64);
    g->adjacency[(size_t)b * g->rowWords + a / 64] |= UINT64_C(1) << (a % 64);
    ++g->degree[a]; ++g->degree[b]; ++g->edgeCount;
}

static int vertexIndex(const InterferenceGraph *g, int id) {
    return id >= 0 && id < g->registerLimit ? g->indexById[id] : -1;
}

int addInterferenceEdge(InterferenceGraph *g, int a, int b) {
    int first = vertexIndex(g, a), second = vertexIndex(g, b);
    if (first < 0 || second < 0) return 0;
    connect(g, first, second); /* self pairs and duplicates are no-ops */
    return 1;
}

int interferenceAdjacent(const InterferenceGraph *g, int a, int b) {
    return interferenceAdjacentIndex(g, vertexIndex(g, a), vertexIndex(g, b));
}

/* Only actual local values used/defined by emitted IR or by a Phi edge are
 * candidates. A dead definition is still included: codegen may emit it. */
static void collect(const LiveFunction *a, unsigned char *present, const uint64_t *set) {
    for (int id = 0; id < a->registerLimit; ++id)
        if (livenessContains(set, id) && !livenessContains(a->stackSlots, id))
            present[id] = 1;
}

/* Explicit cliques capture simultaneously needed values including parameters
 * with implicit entry definitions. Def x OUT prevents clobbering a live value.
 * Def x USE is deliberately conservative for existing multi-instruction
 * lowering (result registers may be written before all inputs are consumed).
 * No move coalescing or early-clobber relaxation is done in this batch. */
static void clique(InterferenceGraph *g, const uint64_t *set, int *members) {
    int n = 0;
    for (int v = 0; v < g->vertexCount; ++v)
        if (livenessContains(set, g->virtualIds[v])) members[n++] = v;
    for (int i = 0; i < n; ++i)
        for (int j = i + 1; j < n; ++j) connect(g, members[i], members[j]);
}

static void cross(InterferenceGraph *g, const uint64_t *defs, const uint64_t *set) {
    for (int d = 0; d < g->vertexCount; ++d) {
        if (!livenessContains(defs, g->virtualIds[d])) continue;
        for (int v = 0; v < g->vertexCount; ++v)
            if (livenessContains(set, g->virtualIds[v])) connect(g, d, v);
    }
}

InterferenceGraph *buildInterferenceGraph(const MIPSFunc *func, const LiveFunction *a) {
    if (!func || !a || func->basicBlocksSize != a->blockCount || a->registerLimit <= 0) return NULL;
    unsigned char *present = calloc((size_t)a->registerLimit, sizeof(unsigned char));
    int *ids = calloc((size_t)a->registerLimit, sizeof(int));
    int *members = NULL;
    InterferenceGraph *g = NULL;
    if (!present || !ids) goto fail;
    for (int k = 0; k < a->blockCount; ++k) {
        const LiveBlock *b = &a->blocks[k];
        const MidEndBasicBlock *ir = func->basicBlocks[k]->midEndBlock;
        if (ir->instructionsSize != b->instructionCount || ir->labelNum != b->label) goto fail;
        for (int j = 0; j < b->instructionCount; ++j) {
            collect(a, present, b->instructions[j].use);
            collect(a, present, b->instructions[j].def);
        }
        for (int e = 0; e < b->edgeCount; ++e) collect(a, present, b->edges[e].use);
    }
    int count = 0;
    for (int id = 0; id < a->registerLimit; ++id)
        if (present[id]) ids[count++] = id;
    g = newInterferenceGraph(a->registerLimit, ids, count);
    if (!g) goto fail;
    if (count) {
        members = calloc((size_t)count, sizeof(int));
        if (!members) goto fail;
    }
    for (int k = 0; k < a->blockCount; ++k) {
        const LiveBlock *b = &a->blocks[k];
        const MidEndBasicBlock *ir = func->basicBlocks[k]->midEndBlock;
        for (int j = 0; j < b->instructionCount; ++j) {
            const LiveInstruction *i = &b->instructions[j];
            clique(g, i->in, members); clique(g, i->out, members); clique(g, i->def, members);
            cross(g, i->def, i->out); cross(g, i->def, i->use);
            if (ir->instructions[j]->opCode == LLVM__CALL) {
                for (int v = 0; v < count; ++v) {
                    int id = g->virtualIds[v];
                    if (livenessContains(i->in, id) && livenessContains(i->out, id) &&
                        !livenessContains(i->def, id)) g->liveAcrossCall[v] = 1;
                }
            }
        }
        for (int e = 0; e < b->edgeCount; ++e)
            clique(g, b->edges[e].live, members);
        /* Phi destinations on edges are private stack stores, not virtual
         * definitions. Their IDs become candidates only at actual Phi loads. */
    }
    free(present); free(ids); free(members);
    return g;
fail:
    free(present); free(ids); free(members); freeInterferenceGraph(g);
    fprintf(stderr, "compiler: interference graph construction failed in %s\n", func->funcName);
    return NULL;
}
