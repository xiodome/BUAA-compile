#ifndef COMPILER_INTERFERENCE_H
#define COMPILER_INTERFERENCE_H

#include <stddef.h>
#include <stdint.h>
#include "liveness.h"

/* Graph indices are dense; all public value IDs are function-local virtual
 * registers. The adjacency matrix stores one packed bit row per vertex. */
typedef struct InterferenceGraph {
    int registerLimit, vertexCount;
    size_t rowWords, edgeCount;
    int *virtualIds, *indexById, *degree;
    unsigned char *liveAcrossCall;
    uint64_t *adjacency;
} InterferenceGraph;

/* Sorted, unique virtual IDs are required. An empty graph is valid. */
InterferenceGraph *newInterferenceGraph(int registerLimit, const int *ids, int count);
void freeInterferenceGraph(InterferenceGraph *g);
int addInterferenceEdge(InterferenceGraph *g, int a, int b);
int interferenceAdjacent(const InterferenceGraph *g, int a, int b);
int interferenceAdjacentIndex(const InterferenceGraph *g, int a, int b);

/* Read-only construction from the exact backend IR/liveness pair. All emitted
 * blocks are covered; alloca addresses are excluded from coloring candidates. */
InterferenceGraph *buildInterferenceGraph(const MIPSFunc *func, const LiveFunction *live);

#endif
