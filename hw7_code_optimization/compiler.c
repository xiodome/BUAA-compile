#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#include "global.h"

FILE *TESTFILE = NULL;
int optimizationLevel_midend = OPTIMIZATION_LEVEL_BASIC;
int optimizationLevel_backend = OPTIMIZATION_LEVEL_NONE;
int enableGVN = 1;
int enableBackendCleanup = 1;
int dumpLiveness = 0;
int dumpGraphColor = 0;
int useGraphRegalloc = 0;
CompilerMetrics compilerMetrics = {0};

static void writeIRMetrics(FILE *out, const IRMetrics *m) {
    fprintf(out, "{\"instructions\":%llu,\"loads\":%llu,\"stores\":%llu,"
            "\"allocas\":%llu,\"phis\":%llu,\"arithmetic\":%llu}",
            m->instructions, m->loads, m->stores, m->allocas, m->phis, m->arithmetic);
}

static void writeCompilerMetrics(void) {
    FILE *out = openDump("metrics.json");
    const char *passes = optimizationLevel_midend == OPTIMIZATION_LEVEL_NONE ? "none" :
        (enableGVN ? "mem2reg+gvn" : "mem2reg");
    fprintf(out, "{\n  \"schema_version\":1,\n  \"passes\":\"%s\",\n  \"backend_cleanup\":%s,\n",
            passes, enableBackendCleanup ? "true" : "false");
    fprintf(out, "  \"ir_before\":"); writeIRMetrics(out, &compilerMetrics.irBefore);
    fprintf(out, ",\n  \"ir_after\":"); writeIRMetrics(out, &compilerMetrics.irAfter);
    fprintf(out, ",\n  \"regalloc\":\"%s\"", useGraphRegalloc ? "graph" : "lru");
    fprintf(out, ",\n  \"register_evictions\":%llu,\n  \"spill_stores\":%llu,\n"
            "  \"spill_reloads\":%llu,\n  \"allocator_stack_loads\":%llu,\n"
            "  \"elided_call_saves\":%llu,\n  \"elided_call_restores\":%llu,\n"
            "  \"elided_fallthrough_jumps\":%llu",
            compilerMetrics.registerEvictions, compilerMetrics.spillStores,
            compilerMetrics.spillReloads, compilerMetrics.allocatorStackLoads,
            compilerMetrics.elidedCallSaves, compilerMetrics.elidedCallRestores,
            compilerMetrics.elidedFallthroughJumps);
    fprintf(out, ",\n  \"graph_colored_values\":%llu,\n  \"graph_spilled_values\":%llu,\n"
            "  \"graph_callee_save_stores\":%llu,\n  \"graph_callee_save_restores\":%llu,\n"
            "  \"graph_phi_stores\":%llu,\n  \"graph_phi_loads\":%llu\n}\n",
            compilerMetrics.graphColoredValues, compilerMetrics.graphSpilledValues,
            compilerMetrics.graphCalleeSaveStores, compilerMetrics.graphCalleeSaveRestores,
            compilerMetrics.graphPhiStores, compilerMetrics.graphPhiLoads);
    closeOutput(out);
}

static void usage(FILE *out) {
    fprintf(out,
        "Usage: Compiler [input.sy] [-O0|-O1] [-o file] [--dump-dir dir] [--error-file file]\n"
        "  -O0               Baseline: basic-block preparation only\n"
        "  -O1               Mem2Reg and GVN (default)\n"
        "  --passes MODE     none | mem2reg | mem2reg+gvn (last pass selector wins)\n"
        "  --backend-cleanup on|off  Toggle call-save/fallthrough jump cleanup (default: on)\n"
        "  --regalloc MODE   lru (default) | graph (last allocator selector wins)\n"
        "  --dump-liveness   Emit backend IR liveness analysis in liveness.json\n"
        "  --dump-regalloc   Emit graph-coloring plan in regalloc.json (analysis only)\n"
        "  -o FILE           MIPS assembly (default: mips.txt)\n"
        "  --dump-dir DIR    Intermediate artifacts (default: Output)\n"
        "  --error-file FILE Course-format diagnostics (default: error.txt)\n"
        "  -h, --help        Show this message\n"
        "With no arguments, compile testfile.txt in the current directory.\n");
}

int main(int argc, char **argv) {
    const char *input = NULL, *assembly = "mips.txt", *diagnostics = "error.txt";
    const char *dumpDir = "Output";
    for (int i = 1; i < argc; ++i) {
        const char *arg = argv[i];
        if (!strcmp(arg, "--help") || !strcmp(arg, "-h")) {
            usage(stdout); return COMPILE_OK;
        } else if (!strcmp(arg, "-O0")) { optimizationLevel_midend = OPTIMIZATION_LEVEL_NONE; enableGVN = 0; }
        else if (!strcmp(arg, "-O1")) { optimizationLevel_midend = OPTIMIZATION_LEVEL_BASIC; enableGVN = 1; }
        else if (!strcmp(arg, "--dump-liveness")) dumpLiveness = 1;
        else if (!strcmp(arg, "--dump-regalloc")) dumpGraphColor = 1;
        else if (!strcmp(arg, "--passes") || !strcmp(arg, "--backend-cleanup") || !strcmp(arg, "--regalloc")) {
            if (++i >= argc) { fprintf(stderr, "compiler: missing argument to %s\n", arg); return COMPILE_USAGE_ERROR; }
            const char *value = argv[i];
            if (!strcmp(arg, "--passes")) {
                if (!strcmp(value, "none")) { optimizationLevel_midend = OPTIMIZATION_LEVEL_NONE; enableGVN = 0; }
                else if (!strcmp(value, "mem2reg")) { optimizationLevel_midend = OPTIMIZATION_LEVEL_BASIC; enableGVN = 0; }
                else if (!strcmp(value, "mem2reg+gvn")) { optimizationLevel_midend = OPTIMIZATION_LEVEL_BASIC; enableGVN = 1; }
                else { fprintf(stderr, "compiler: invalid pass configuration '%s'\n", value); return COMPILE_USAGE_ERROR; }
            } else if (!strcmp(arg, "--regalloc")) {
                if (!strcmp(value, "lru")) useGraphRegalloc = 0;
                else if (!strcmp(value, "graph")) useGraphRegalloc = 1;
                else { fprintf(stderr, "compiler: invalid register allocator '%s'\n", value); return COMPILE_USAGE_ERROR; }
            } else {
                if (!strcmp(value, "on")) enableBackendCleanup = 1;
                else if (!strcmp(value, "off")) enableBackendCleanup = 0;
                else { fprintf(stderr, "compiler: invalid backend cleanup '%s'\n", value); return COMPILE_USAGE_ERROR; }
            }
        }
        else if (!strcmp(arg, "-o") || !strcmp(arg, "--dump-dir") || !strcmp(arg, "--error-file")) {
            if (i + 1 >= argc || !argv[i + 1][0] || argv[i + 1][0] == '-') {
                fprintf(stderr, "compiler: missing argument to %s\n", arg); return COMPILE_USAGE_ERROR;
            }
            const char *value = argv[++i];
            if (!strcmp(arg, "-o")) assembly = value;
            else if (!strcmp(arg, "--dump-dir")) dumpDir = value;
            else diagnostics = value;
        } else if (arg[0] == '-' || !arg[0] || input) {
            fprintf(stderr, "compiler: unexpected argument '%s'\n", arg);
            usage(stderr); return COMPILE_USAGE_ERROR;
        } else input = arg;
    }
    if (!input) input = "testfile.txt";
    TESTFILE = fopen(input, "r");
    if (!TESTFILE) {
        fprintf(stderr, "compiler: cannot open '%s': %s\n", input, strerror(errno));
        return COMPILE_IO_ERROR;
    }
    configureOutputs(input, assembly, diagnostics, dumpDir);
    fprintfErrors();

    Lexer();
    if (ferror(TESTFILE)) {
        fprintf(stderr, "compiler: failed to read '%s'\n", input);
        fclose(TESTFILE); freeLexer(); freeError(); return COMPILE_IO_ERROR;
    }
    printf("Lexer finished!\n");
    Parser();
    printf("Parser finished!\n");
    Symbol();
    printf("Symbol finished!\n");

    int result = isError ? COMPILE_SOURCE_ERROR : COMPILE_OK;
    if (isError) {
        fprintf(stderr, "compiler: source contains %d error(s)\n", errorCount);
    } else {
        LLVM();
        printf("LLVM finished!\n");
        LLVMOptimization(optimizationLevel_midend);
        printf("Mid-end finished! LEVEL:%d\n", optimizationLevel_midend);
        Mips();
        printf("MIPS finished!\n");
        writeCompilerMetrics();
    }

    fclose(TESTFILE);
    freeLexer();
    freeParser();
    freeSymbol();
    if (result == COMPILE_OK) {
        freeLLVM();
        freeMidEnd(optimizationLevel_midend);
        freeMIPS();
    }
    freeError();
    return result;
}
