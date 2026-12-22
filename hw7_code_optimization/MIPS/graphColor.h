#ifndef COMPILER_GRAPH_COLOR_H
#define COMPILER_GRAPH_COLOR_H

#include "interference.h"

/* MIPS register numbers 8..15 ($t0..$t7), 16..23 ($s0..$s7).
 * $t8/$t9 and other special registers remain reserved for lowering.
 * The graph backend preserves used saved colors across user calls.
 * Cross-call values may use only saved colors or spill. */
#define GRAPH_DEFAULT_PALETTE UINT32_C(0x00ffff00)
#define GRAPH_SAVED_PALETTE UINT32_C(0x00ff0000)
#define GRAPH_SPILLED (-1)

typedef struct GraphColoring {
    int vertexCount, spillCount, potentialSpillCount;
    uint32_t palette;
    int *physical;                 /* indexed by dense graph vertex */
    int *simplifyOrder;            /* dense indices, pop in reverse order */
    unsigned char *potentialSpill; /* marked during Simplify, not necessarily spilled */
} GraphColoring;

uint32_t graphAllowedColors(const InterferenceGraph *g, int vertex, uint32_t palette);
GraphColoring *colorInterferenceGraph(const InterferenceGraph *g, uint32_t palette);
int verifyGraphColoring(const InterferenceGraph *g, const GraphColoring *c);
void freeGraphColoring(GraphColoring *c);

/* Analysis-only dump. No MIPS code-generation state is changed. */
int writeGraphColorReport(FILE *out, const MIPSText *text, int loweredPhi);

#endif
