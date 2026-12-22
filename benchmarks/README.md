# Benchmark design

The benchmark evaluates the phase-2 compiler on a matched set of sources and inputs. It imports the 10 valid regression cases (11 inputs) from `tests/cases.json` and adds `hot_loop`, `call_heavy`, and `register_pressure` (three inputs). This is a small, deterministic engineering suite, not an industry benchmark.

## Profiles

| Profile | CLI | What changes |
|---|---|---|
| baseline | `--passes none --backend-cleanup off` | Basic-block preparation, existing instruction selection and LRU allocator remain enabled |
| mem2reg | `--passes mem2reg --backend-cleanup off` | Reachability, CFG, dominance, SSA construction and necessary Phi lowering |
| gvn | `--passes mem2reg+gvn --backend-cleanup off` | Adds GVN, including its existing constant/algebraic simplification |
| full | `--passes mem2reg+gvn --backend-cleanup on` | Additionally removes the existing redundant call save/restore and fallthrough jumps |

GVN depends on the existing SSA pipeline; GVN-only is intentionally not exposed. The first comparison measures the combined CFG/SSA pipeline, not a pure standalone Mem2Reg pass. `-O0` and `-O1` retain phase-1 semantics with backend cleanup enabled by default, so benchmark baseline is explicitly different from legacy `-O0`.

## Run

```
cmake --build build --target benchmark-static
cmake --build build --target benchmark  # requires MARS_JAR configured in CMake
```

Or directly (use actual paths):

```
python benchmarks/run_benchmarks.py --compiler build/bin/Compiler.exe --mars-jar "D:/tools/Mars.jar" --java "C:/Program Files/Java/jdk-17/bin/java.exe" --repeats 3 --jobs 4 --timeout 60
```

`--compile-only` explicitly skips execution. The command fails if any selected compilation, simulator execution, exact output comparison, or metric validation fails. `--output` selects a fresh/empty run directory; `--output-root` chooses the parent for auto-timestamped runs. Compile wall time is measured sequentially; only independent simulator executions use `--jobs` parallelism. The helper queries MARS's `ic` counter with isolated in-memory Preferences rather than using the user's GUI preferences or Windows registry. A JDK containing `javac` is needed; specify `--javac` if not next to Java or in PATH.

## Metrics and evidence

- IR before/after: compiler-native opcode counts after common basic-block preparation, before/after the selected middle-end passes. Ignore labels; count reachable SSA Phi nodes once before lowering. Load, store, alloca, arithmetic and Phi are broken out separately. In the baseline the before/after counters match.
- Assembly: static emitted instruction lines in `.text`, including pseudo instructions; exclude directives, labels, comments, and data. `mips_memory` is the total of static `lw` and `sw` lines.
- Dynamic instructions: MARS `ic` executed basic instruction count for a concrete input. Assembly must execute successfully and its exact stdout must match expected output. This is not elapsed execution time.
- Register metrics: compile-time LRU evictions when all registers are occupied, emitted spill stores, allocator-emitted reloads of previously LRU-spilled virtual registers, and all stack loads emitted by the allocator. These are not dynamic counts. Additional counters track removed call-save/restore and fallthrough jump instructions.
- Compile time: median wall time over `--repeats` subprocess invocations; includes startup, diagnostics/IR dump I/O and code generation, not only the optimizer. Aggregates sum per-case medians. Identical repetitions must have identical static counters.
- Aggregation: `reduction = (before-after)/before × 100%`; a zero baseline is N/A. Static metrics sum equal workload sets and, in full mode, require every runtime input to pass in every profile. Runtime metrics sum matching successful input runs. Failures are retained and reported, never silently treated as a successful result.

Each run includes metadata (compiler/JAR hashes, source hashes, input/output expectations, settings), `compile.csv`, `execution.csv`, `summary.json`, `report.md` and per-case artifacts/logs. The report is generated even if individual jobs fail. These outputs remain in `build/benchmarks/` and are ignored by Git; a selected measurement snapshot is kept in `results/phase2/` for documentation.

## Phase 3: paired register allocator benchmarks

`run_regalloc_benchmarks.py` is a separate experiment; it does not replace phase 2's four-profile ablation. It evaluates LRU and graph on the same compiler, source, inputs, pass configuration and cleanup setting. It uses the 13 phase-2 workloads plus `phi_parallel_swap` and `cross_call_spill` from the accepted register allocator tests. By default it evaluates all three pass configurations independently, with backend cleanup on and three sequential compilations per strategy (alternating order within each pair). IR digests must match across strategies, and both the emitted assembly and counters must be deterministic across repeats.

```powershell
cmake --build build --target benchmark-regalloc-static
cmake --build build --target benchmark-regalloc  # requires configured MARS_JAR
```

```powershell
python benchmarks/run_regalloc_benchmarks.py --compiler build/bin/Compiler.exe --mars-jar "D:/tools/Mars.jar" --java "C:/Program Files/Java/jdk-17/bin/java.exe" --passes all --backend-cleanup on --repeats 3 --jobs 4
```

Select one pass group with `--passes none`, `mem2reg` or `mem2reg+gvn`; pass `--backend-cleanup off` for a separate controlled run, or `--compile-only` for static checks. Output defaults to a fresh timestamped directory under `build/regalloc-benchmarks/`. Reports, CSVs and JSON retain failed rows; each pass's aggregate uses only complete workload pairs (every input must pass in runtime mode). A failure makes the command fail, and a zero baseline has no percentage reduction. Graph spilled values and LRU evictions are different events; compare static emitted spill/reload instructions and total instruction counts instead. The compiler backends also differ in instruction selection, stack frames and register palettes: this is a paired end-to-end backend experiment, not an isolated algorithm microbenchmark.

The phase-3 snapshot in [`results/phase3/`](results/phase3/) records the measured 90/90 compile configurations and 102/102 real MARS runs. O1 dynamic instructions total 2865 (LRU) versus 2630 (graph), a reduction of 8.20% on this suite. The register pressure workload regresses from 129 to 157 dynamic instructions, so graph is not uniformly superior. See [phase-3 batch-4 acceptance](../docs/phase3-batch4-acceptance.md) for detailed analysis. Dynamic instruction counts are not elapsed execution time.
