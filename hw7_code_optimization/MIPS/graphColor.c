#include <stdlib.h>
#include "../global.h"
#include "graphColor.h"

_Static_assert($t0 == 8 && $t7 == 15 && $s0 == 16 && $s7 == 23,
               "graph palettes must follow the MIPS register enum");

uint32_t graphAllowedColors(const InterferenceGraph *g, int v, uint32_t palette) {
    return palette & (g->liveAcrossCall[v] ? GRAPH_SAVED_PALETTE : GRAPH_DEFAULT_PALETTE);
}

static int colorCount(uint32_t mask) {
    int n = 0;
    while (mask) { ++n; mask &= mask - 1; }
    return n;
}

void freeGraphColoring(GraphColoring *c) {
    if (!c) return;
    free(c->physical); free(c->simplifyOrder); free(c->potentialSpill); free(c);
}

/* Deterministic optimistic Simplify/Select. Remove a node if its remaining
 * degree is smaller than its legal palette. Otherwise remove the highest
 * degree node optimistically; tie-break by ascending virtual ID. On Select,
 * spill only if all its legal colors are occupied by colored neighbors.
 * This is heuristic, not an optimal minimum-spill graph coloring solver. */
GraphColoring *colorInterferenceGraph(const InterferenceGraph *g, uint32_t palette) {
    if (!g || (palette & ~GRAPH_DEFAULT_PALETTE)) return NULL;
    GraphColoring *c = calloc(1, sizeof(*c));
    if (!c) return NULL;
    c->palette = palette; c->vertexCount = g->vertexCount;
    int n = g->vertexCount;
    if (!n) return c;
    int *degree = calloc((size_t)n, sizeof(int));
    unsigned char *removed = calloc((size_t)n, sizeof(unsigned char));
    c->physical = calloc((size_t)n, sizeof(int));
    c->simplifyOrder = calloc((size_t)n, sizeof(int));
    c->potentialSpill = calloc((size_t)n, sizeof(unsigned char));
    if (!degree || !removed || !c->physical || !c->simplifyOrder || !c->potentialSpill) goto fail;
    for (int v = 0; v < n; ++v) {
        degree[v] = g->degree[v]; c->physical[v] = GRAPH_SPILLED;
    }
    for (int k = 0; k < n; ++k) {
        int chosen = -1, highest = -1;
        for (int v = 0; v < n; ++v) {
            if (removed[v]) continue;
            if (degree[v] < colorCount(graphAllowedColors(g, v, palette))) { chosen = v; break; }
            if (highest < 0 || degree[v] > degree[highest]) highest = v;
        }
        if (chosen < 0) {
            chosen = highest;
            c->potentialSpill[chosen] = 1; ++c->potentialSpillCount;
        }
        c->simplifyOrder[k] = chosen; removed[chosen] = 1;
        for (int v = 0; v < n; ++v)
            if (!removed[v] && interferenceAdjacentIndex(g, chosen, v)) --degree[v];
    }
    for (int k = n - 1; k >= 0; --k) {
        int v = c->simplifyOrder[k];
        uint32_t available = graphAllowedColors(g, v, palette);
        for (int u = 0; u < n; ++u)
            if (c->physical[u] >= 0 && interferenceAdjacentIndex(g, v, u))
                available &= ~(UINT32_C(1) << c->physical[u]);
        for (int r = 0; r < 32; ++r)
            if (available & (UINT32_C(1) << r)) { c->physical[v] = r; break; }
        if (c->physical[v] == GRAPH_SPILLED) ++c->spillCount;
    }
    free(degree); free(removed);
    if (!verifyGraphColoring(g, c)) { freeGraphColoring(c); return NULL; }
    return c;
fail:
    free(degree); free(removed); freeGraphColoring(c); return NULL;
}

int verifyGraphColoring(const InterferenceGraph *g, const GraphColoring *c) {
    if (!g || !c || c->vertexCount != g->vertexCount || (c->palette & ~GRAPH_DEFAULT_PALETTE)) return 0;
    int n = g->vertexCount, spills = 0, potential = 0;
    if (!n) return c->spillCount == 0 && c->potentialSpillCount == 0;
    if (!c->physical || !c->simplifyOrder || !c->potentialSpill) return 0;
    unsigned char *seen = calloc((size_t)n, sizeof(unsigned char));
    if (!seen) return 0;
    int valid = 1;
    for (int v = 0; v < n && valid; ++v) {
        int order = c->simplifyOrder[v], r = c->physical[v];
        if (order < 0 || order >= n || seen[order] || c->potentialSpill[v] > 1) { valid = 0; break; }
        seen[order] = 1;
        potential += c->potentialSpill[v];
        if (r == GRAPH_SPILLED) {
            ++spills;
            if (!c->potentialSpill[v]) valid = 0;
            continue;
        }
        if (r < 0 || r >= 32 || !(graphAllowedColors(g, v, c->palette) & (UINT32_C(1) << r))) {
            valid = 0; break;
        }
        for (int u = v + 1; u < n; ++u)
            if (c->physical[u] == r && interferenceAdjacentIndex(g, v, u)) { valid = 0; break; }
    }
    free(seen);
    return valid && spills == c->spillCount && potential == c->potentialSpillCount;
}

static void writePalette(FILE *out, uint32_t mask) {
    fputc('[', out);
    int first = 1;
    for (int r = 0; r < 32; ++r) {
        if (!(mask & (UINT32_C(1) << r))) continue;
        fprintf(out, "%s%d", first ? "" : ",", r); first = 0;
    }
    fputc(']', out);
}

static void writeFunction(FILE *out, const MIPSFunc *func, const InterferenceGraph *g, const GraphColoring *c) {
    fprintf(out, "{\"name\":\"%s\",\"vertex_count\":%d,\"edge_count\":%zu,"
                 "\"potential_spill_count\":%d,\"spill_count\":%d,\"verified\":true,\"nodes\":[\n",
            func->funcName, g->vertexCount, g->edgeCount, c->potentialSpillCount, c->spillCount);
    for (int v = 0; v < g->vertexCount; ++v) {
        int r = c->physical[v];
        fprintf(out, "%s{\"id\":%d,\"degree\":%d,\"live_across_call\":%s,"
                     "\"potential_spill\":%s,\"allowed_registers\":",
                v ? ",\n" : "", g->virtualIds[v], g->degree[v], g->liveAcrossCall[v] ? "true" : "false",
                c->potentialSpill[v] ? "true" : "false");
        writePalette(out, graphAllowedColors(g, v, c->palette));
        if (r == GRAPH_SPILLED)
            fprintf(out, ",\"status\":\"spill\",\"physical_register\":null,\"register_name\":null}");
        else
            fprintf(out, ",\"status\":\"colored\",\"physical_register\":%d,\"register_name\":\"$%c%d\"}",
                    r, r < $s0 ? 't' : 's', r < $s0 ? r - $t0 : r - $s0);
    }
    fprintf(out, "\n],\"edges\":[");
    int first = 1;
    for (int i = 0; i < g->vertexCount; ++i)
        for (int j = i + 1; j < g->vertexCount; ++j)
            if (interferenceAdjacentIndex(g, i, j)) {
                fprintf(out, "%s[%d,%d]", first ? "" : ",", g->virtualIds[i], g->virtualIds[j]);
                first = 0;
            }
    fprintf(out, "],\"simplify_order\":[");
    for (int k = 0; k < g->vertexCount; ++k)
        fprintf(out, "%s%d", k ? "," : "", g->virtualIds[c->simplifyOrder[k]]);
    fprintf(out, "]}");
}

int writeGraphColorReport(FILE *out, const MIPSText *text, int loweredPhi) {
    fprintf(out, "{\"schema_version\":1,\"mode\":\"analysis-only\","
                 "\"algorithm\":\"optimistic-simplify-select\",\"palette\":");
    writePalette(out, GRAPH_DEFAULT_PALETTE);
    fprintf(out, ",\"cross_call_palette\":"); writePalette(out, GRAPH_SAVED_PALETTE);
    fprintf(out, ",\"functions\":[\n");
    for (int f = 0; f < text->mipsFuncsSize; ++f) {
        const MIPSFunc *func = text->mipsFuncs[f];
        LiveFunction *a = analyzeLiveness(func, loweredPhi);
        if (!a) return 0;
        InterferenceGraph *g = buildInterferenceGraph(func, a);
        freeLiveness(a);
        if (!g) return 0;
        GraphColoring *c = colorInterferenceGraph(g, GRAPH_DEFAULT_PALETTE);
        if (!c) {
            fprintf(stderr, "compiler: graph coloring or validation failed in %s\n", func->funcName);
            freeInterferenceGraph(g); return 0;
        }
        if (f) fprintf(out, ",\n");
        writeFunction(out, func, g, c);
        freeGraphColoring(c); freeInterferenceGraph(g);
    }
    fprintf(out, "\n]}\n");
    return 1;
}
