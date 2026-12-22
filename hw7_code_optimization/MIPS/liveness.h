#ifndef COMPILER_LIVENESS_H
#define COMPILER_LIVENESS_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

typedef struct MIPSFunc MIPSFunc;
typedef struct MIPSText MIPSText;

/* Sets are function-local virtual-register IDs, never physical registers. */
typedef struct LiveInstruction {
    uint64_t *use, *def, *in, *out;
} LiveInstruction;

typedef struct LiveEdge {
    int target;                 /* index in the selected backend block array */
    uint64_t *use;              /* sources of lowered Phi stack stores */
    uint64_t *phiDestinations;  /* stack destinations, NOT virtual-register defs */
    uint64_t *live;             /* successor IN union edge USE */
} LiveEdge;

typedef struct LiveBlock {
    int label, reachable, instructionCount, edgeCount;
    uint64_t *use, *def, *in, *out;
    LiveInstruction *instructions;
    LiveEdge edges[2];
} LiveBlock;

typedef struct LiveFunction {
    size_t words;
    int registerLimit, blockCount, iterations;
    uint64_t *stackSlots;      /* alloca IDs: symbolic addresses, not color candidates */
    LiveBlock *blocks;
} LiveFunction;

/* Read-only analysis of the actual post-Phi-lowering input to MIPS generation.
 * Returns NULL on invalid IR or allocation failure (diagnostic on stderr).
 * Caller owns the result. No global register allocator state is modified. */
LiveFunction *analyzeLiveness(const MIPSFunc *function, int loweredPhi);
void freeLiveness(LiveFunction *analysis);
int livenessContains(const uint64_t *set, int id);
int writeLivenessReport(FILE *out, const MIPSText *text, int loweredPhi);

#endif
