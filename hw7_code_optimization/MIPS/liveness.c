#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "../global.h"
#include "liveness.h"

/* Bitset storage is allocated per set. All sets start empty. */
static uint64_t *newSet(size_t words) {
    return calloc(words, sizeof(uint64_t));
}

int livenessContains(const uint64_t *set, int id) {
    return (set[id / 64] >> (id % 64)) & UINT64_C(1);
}

static void add(uint64_t *set, int id) {
    set[id / 64] |= UINT64_C(1) << (id % 64);
}

static int addLocal(const LiveFunction *a, uint64_t *set, int source, int id) {
    if (source != SOURCE_LOCAL) return 1;
    if (id < 0 || id >= a->registerLimit) return 0;
    add(set, id);
    return 1;
}

static int allocInstruction(LiveInstruction *i, size_t words) {
    i->use = newSet(words); i->def = newSet(words);
    i->in = newSet(words); i->out = newSet(words);
    return i->use && i->def && i->in && i->out;
}

/* Decode the existing LLVM-like operand layout, not the text dump.
 * Store uses BOTH value and address; alloca defines an address; a void call
 * has no result; labels, constants and global symbols are not local values.
 * A lowered Phi instruction is a load from its private stack slot. */
static int decode(const LiveFunction *a, const Instruction *ir, LiveInstruction *i) {
    int firstUse = 0, endUse = ir->valuesSize, defines = 0;
    if (endUse < 0 || endUse > 128) return 0;
    switch (ir->opCode) {
        case LLVM__ADD: case LLVM__SUB: case LLVM__MUL: case LLVM__DIV:
        case LLVM__REM: case LLVM__ICMP: case LLVM__LOAD:
        case LLVM__GETELEMENTPTR: case LLVM__ZEXT:
            defines = 1; firstUse = 1; break;
        case LLVM__CALL:
            defines = ir->type_Type[0] != LLVM__VOID;
            firstUse = 2; break;
        case LLVM__ALLOCA: case LLVM__PHI:
            if (ir->valuesSize != 1) return 0;
            defines = 1; firstUse = endUse; break;
        case LLVM__STORE: case LLVM__RET: break;
        case LLVM__LABEL: firstUse = endUse; break;
        case LLVM__BR:
            if (endUse != 1 && endUse != 3) return 0;
            endUse = endUse == 3 ? 1 : 0; break;
        default: return 0;
    }
    if (defines && (ir->valuesSize < 1 || ir->value_Source[0] != SOURCE_LOCAL ||
                    !addLocal(a, i->def, ir->value_Source[0], ir->value_Index[0]))) return 0;
    for (int k = firstUse; k < endUse; ++k)
        if (!addLocal(a, i->use, ir->value_Source[k], ir->value_Index[k])) return 0;
    return 1;
}

static int findBlock(const LiveFunction *a, int label) {
    for (int b = 0; b < a->blockCount; ++b)
        if (a->blocks[b].label == label) return b;
    return -1;
}

static int addEdge(LiveFunction *a, LiveBlock *b, int label) {
    int target = findBlock(a, label);
    if (target < 0) return 0;
    for (int e = 0; e < b->edgeCount; ++e)
        if (b->edges[e].target == target) return 1;
    if (b->edgeCount == 2) return 0;
    LiveEdge *edge = &b->edges[b->edgeCount++];
    edge->target = target;
    edge->use = newSet(a->words);
    edge->phiDestinations = newSet(a->words);
    edge->live = newSet(a->words);
    return edge->use && edge->phiDestinations && edge->live;
}

/* Reconstruct successors from actual terminators: the pre-optimization CFG
 * can contain removed branches. A constant branch emits only its taken edge.
 * Phi metadata lives beyond valuesSize: (dst, src) or (dst, src, label). */
static int decodeEdges(LiveFunction *a, LiveBlock *b, const Instruction *ir, int loweredPhi) {
    if (ir->opCode == LLVM__RET) return 1;
    if (ir->opCode != LLVM__BR) return 0;
    int n = ir->valuesSize;
    if (n == 1) {
        if (!addEdge(a, b, ir->value_Index[0])) return 0;
    } else if (n == 3) {
        if (ir->value_Source[0] == SOURCE_CONSTNUM) {
            if (!addEdge(a, b, ir->value_Index[ir->value_Index[0] ? 1 : 2])) return 0;
        } else if (!addEdge(a, b, ir->value_Index[1]) || !addEdge(a, b, ir->value_Index[2])) return 0;
    } else return 0;
    if (!loweredPhi || ir->modifier <= 0) return 1;
    int stride = n == 1 ? 2 : 3;
    if (ir->modifier > (128 - n) / stride) return 0;
    for (int k = 0; k < ir->modifier; ++k) {
        int base = n + stride * k;
        int label = n == 1 ? ir->value_Index[0] : ir->value_Index[base + 2];
        if (ir->value_Source[base + 1] == -1) continue; /* undefined Phi input: no store */
        for (int e = 0; e < b->edgeCount; ++e) {
            LiveEdge *edge = &b->edges[e];
            if (a->blocks[edge->target].label != label) continue;
            if (ir->value_Source[base] != SOURCE_LOCAL ||
                !addLocal(a, edge->phiDestinations, SOURCE_LOCAL, ir->value_Index[base]) ||
                !addLocal(a, edge->use, ir->value_Source[base + 1], ir->value_Index[base + 1])) return 0;
        }
    }
    return 1;
}

static int markReachable(LiveFunction *a) {
    if (!a->blockCount) return 1;
    int *queue = calloc((size_t)a->blockCount, sizeof(int));
    if (!queue) return 0;
    int head = 0, tail = 0;
    a->blocks[0].reachable = 1; queue[tail++] = 0;
    while (head < tail) {
        LiveBlock *b = &a->blocks[queue[head++]];
        for (int e = 0; e < b->edgeCount; ++e) {
            int target = b->edges[e].target;
            if (!a->blocks[target].reachable) {
                a->blocks[target].reachable = 1;
                queue[tail++] = target;
            }
        }
    }
    free(queue);
    return 1;
}

static void solve(LiveFunction *a) {
    /* Reverse dataflow to the least fixed point. Edge-use sets are not
     * merged into successor USE; they belong to the predecessor terminator. */
    int changed;
    do {
        changed = 0; ++a->iterations;
        for (int k = a->blockCount - 1; k >= 0; --k) {
            LiveBlock *b = &a->blocks[k];
            for (size_t w = 0; w < a->words; ++w) {
                uint64_t out = 0;
                for (int e = 0; e < b->edgeCount; ++e) {
                    LiveEdge *edge = &b->edges[e];
                    out |= a->blocks[edge->target].in[w] | edge->use[w];
                }
                uint64_t in = b->use[w] | (out & ~b->def[w]);
                if (in != b->in[w] || out != b->out[w]) changed = 1;
                b->in[w] = in; b->out[w] = out;
            }
        }
    } while (changed);
    for (int k = 0; k < a->blockCount; ++k) {
        LiveBlock *b = &a->blocks[k];
        for (int e = 0; e < b->edgeCount; ++e)
            for (size_t w = 0; w < a->words; ++w)
                b->edges[e].live[w] = a->blocks[b->edges[e].target].in[w] | b->edges[e].use[w];
        const uint64_t *live = b->out;
        for (int j = b->instructionCount - 1; j >= 0; --j) {
            LiveInstruction *i = &b->instructions[j];
            for (size_t w = 0; w < a->words; ++w) {
                i->out[w] = live[w];
                i->in[w] = i->use[w] | (i->out[w] & ~i->def[w]);
            }
            live = i->in;
        }
    }
}

LiveFunction *analyzeLiveness(const MIPSFunc *function, int loweredPhi) {
    LiveFunction *a = calloc(1, sizeof(*a));
    int block = -1, instruction = -1;
    if (!a) goto allocationError;
    /* Mirror the existing backend's allocated virtual register ID range.
     * It reserves 128 extra entries; these are not implicitly live. */
    if (function->virtRegsSize < 0 || function->virtRegsSize > INT_MAX - 128 ||
        function->basicBlocksSize < 0) goto invalid;
    a->registerLimit = function->virtRegsSize + 128;
    a->words = ((size_t)a->registerLimit + 63) / 64;
    a->blockCount = function->basicBlocksSize;
    a->stackSlots = newSet(a->words);
    a->blocks = calloc((size_t)a->blockCount, sizeof(*a->blocks));
    if (!a->stackSlots || (a->blockCount && !a->blocks)) goto allocationError;
    for (block = 0; block < a->blockCount; ++block) {
        MidEndBasicBlock *ir = function->basicBlocks[block]->midEndBlock;
        LiveBlock *b = &a->blocks[block];
        b->label = ir->labelNum;
        b->instructionCount = ir->instructionsSize;
        if (b->instructionCount <= 0) goto invalid;
        b->instructions = calloc((size_t)b->instructionCount, sizeof(*b->instructions));
        b->use = newSet(a->words); b->def = newSet(a->words);
        b->in = newSet(a->words); b->out = newSet(a->words);
        if (!b->instructions || !b->use || !b->def || !b->in || !b->out) goto allocationError;
        for (instruction = 0; instruction < b->instructionCount; ++instruction) {
            LiveInstruction *i = &b->instructions[instruction];
            Instruction *ins = ir->instructions[instruction];
            if (!allocInstruction(i, a->words)) goto allocationError;
            if (!decode(a, ins, i)) goto invalid;
            if (ins->opCode == LLVM__ALLOCA) add(a->stackSlots, ins->value_Index[0]);
            for (size_t w = 0; w < a->words; ++w) {
                b->use[w] |= i->use[w] & ~b->def[w];
                b->def[w] |= i->def[w];
            }
        }
    }
    for (block = 0; block < a->blockCount; ++block) {
        MidEndBasicBlock *ir = function->basicBlocks[block]->midEndBlock;
        instruction = ir->instructionsSize - 1;
        if (!decodeEdges(a, &a->blocks[block], ir->instructions[instruction], loweredPhi)) goto invalid;
    }
    if (!markReachable(a)) goto allocationError;
    solve(a);
    return a;
allocationError:
    fprintf(stderr, "compiler: liveness allocation failed in %s\n", function->funcName);
    freeLiveness(a);
    return NULL;
invalid:
    fprintf(stderr, "compiler: invalid liveness IR in %s block %d instruction %d\n",
            function->funcName, block, instruction);
    freeLiveness(a);
    return NULL;
}

void freeLiveness(LiveFunction *a) {
    if (!a) return;
    for (int k = 0; a->blocks && k < a->blockCount; ++k) {
        LiveBlock *b = &a->blocks[k];
        for (int j = 0; b->instructions && j < b->instructionCount; ++j) {
            LiveInstruction *i = &b->instructions[j];
            free(i->use); free(i->def); free(i->in); free(i->out);
        }
        free(b->instructions);
        for (int e = 0; e < b->edgeCount; ++e) {
            free(b->edges[e].use); free(b->edges[e].phiDestinations); free(b->edges[e].live);
        }
        free(b->use); free(b->def); free(b->in); free(b->out);
    }
    free(a->blocks); free(a->stackSlots); free(a);
}

static void writeSet(FILE *out, const LiveFunction *a, const uint64_t *set) {
    fputc('[', out);
    int first = 1;
    for (int id = 0; id < a->registerLimit; ++id) {
        if (!livenessContains(set, id)) continue;
        fprintf(out, "%s%d", first ? "" : ",", id);
        first = 0;
    }
    fputc(']', out);
}

static void writeNamedSet(FILE *out, const LiveFunction *a, const char *name, const uint64_t *set) {
    fprintf(out, ",\"%s\":", name);
    writeSet(out, a, set);
}

static const char *opcodeName(int opcode) {
    static const char *names[] = {"add","sub","mul","div","rem","icmp","call","load",
        "store","alloca","getelementptr","br","ret","label","zext","phi"};
    return names[opcode]; /* decode has already validated it */
}

int writeLivenessReport(FILE *out, const MIPSText *text, int loweredPhi) {
    fprintf(out, "{\"schema_version\":1,\"representation\":\"backend-ir-after-phi-lowering\",\"functions\":[\n");
    for (int f = 0; f < text->mipsFuncsSize; ++f) {
        const MIPSFunc *func = text->mipsFuncs[f];
        LiveFunction *a = analyzeLiveness(func, loweredPhi);
        if (!a) return 0;
        /* SysY function identifiers consist of letters/digits/underscores. */
        fprintf(out, "%s{\"name\":\"%s\",\"parameter_count\":%d,\"register_limit\":%d,\"iterations\":%d",
                f ? ",\n" : "", func->funcName, func->funcAramsSize, a->registerLimit, a->iterations);
        writeNamedSet(out, a, "stack_slots", a->stackSlots);
        fprintf(out, ",\"blocks\":[\n");
        for (int k = 0; k < a->blockCount; ++k) {
            LiveBlock *b = &a->blocks[k];
            fprintf(out, "%s{\"index\":%d,\"label\":%d,\"reachable\":%s",
                    k ? ",\n" : "", k, b->label, b->reachable ? "true" : "false");
            writeNamedSet(out, a, "use", b->use); writeNamedSet(out, a, "def", b->def);
            writeNamedSet(out, a, "in", b->in); writeNamedSet(out, a, "out", b->out);
            fprintf(out, ",\"edges\":[");
            for (int e = 0; e < b->edgeCount; ++e) {
                LiveEdge *edge = &b->edges[e];
                fprintf(out, "%s{\"target\":%d", e ? "," : "", edge->target);
                writeNamedSet(out, a, "use", edge->use);
                writeNamedSet(out, a, "phi_destinations", edge->phiDestinations);
                writeNamedSet(out, a, "live", edge->live);
                fputc('}', out);
            }
            fprintf(out, "],\"instructions\":[\n");
            for (int j = 0; j < b->instructionCount; ++j) {
                LiveInstruction *i = &b->instructions[j];
                Instruction *ir = func->basicBlocks[k]->midEndBlock->instructions[j];
                fprintf(out, "%s{\"index\":%d,\"opcode\":\"%s\"", j ? ",\n" : "", j, opcodeName(ir->opCode));
                writeNamedSet(out, a, "use", i->use); writeNamedSet(out, a, "def", i->def);
                writeNamedSet(out, a, "in", i->in); writeNamedSet(out, a, "out", i->out);
                fputc('}', out);
            }
            fprintf(out, "\n]}");
        }
        fprintf(out, "\n]}");
        freeLiveness(a);
    }
    fprintf(out, "\n]}\n");
    return 1;
}
