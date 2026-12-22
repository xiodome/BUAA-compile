# SysY compiler optimization benchmark

Generated: 2026-12-22T07:44:50.099473+00:00

Compile checks: **52/52**.
MARS output + dynamic instruction checks: **56/56**.
Common successful static workloads: 13; common successful runtime inputs: 14.

## Configuration totals (matched workload/input sets)

| Profile | IR instructions | IR load/store | MIPS instructions | MIPS LW/SW | Dynamic instructions | LRU evictions | Spill stores/reloads | Sum of median compile ms |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| baseline | 401 | 148 | 629 | 175 | 3,272 | 0 | 0/0 | 1,062.497 |
| mem2reg | 215 | 8 | 531 | 83 | 2,890 | 5 | 5/5 | 1,118.957 |
| gvn | 210 | 8 | 525 | 83 | 2,836 | 5 | 5/5 | 1,132.863 |
| full | 210 | 8 | 485 | 77 | 2,571 | 5 | 5/5 | 1,124.553 |

## Sequential ablation

Positive percentages indicate a reduction; negative values indicate an increase. Zero baselines are N/A.

| Comparison | IR instructions | MIPS instructions | MIPS LW/SW | Dynamic instructions |
|---|---:|---:|---:|---:|
| baseline → mem2reg | 46.38% | 15.58% | 52.57% | 11.67% |
| mem2reg → gvn | 2.33% | 1.13% | 0.00% | 1.87% |
| gvn → full | 0.00% | 7.62% | 7.23% | 9.34% |
| baseline → full | 47.63% | 22.89% | 56.00% | 21.42% |

## Failures

None.

## Measurement notes

- IR counts exclude labels and count SSA phi instructions once before lowering. Basic-block preparation remains enabled in all profiles.
- MIPS static counts count emitted assembly instruction lines; LW/SW are static memory instructions, not dynamic accesses.
- Dynamic instructions use MARS `ic` after successful assembly/execution and exact stdout comparison (including pseudoinstruction expansion). Not wall-clock execution time.
- Evictions, spill stores, and spill reloads count compile-time allocator events; reload counts cover allocator-generated reloads only.
- Compile time is median elapsed subprocess wall time per case over repeated compilations, including startup, dump I/O, and MIPS emission; totals sum those medians.
- Aggregate deltas use the intersection of successful workloads/inputs across all profiles. In full mode a workload must pass every runtime input in every profile to contribute to static aggregates. Failures are retained in CSV/JSON and make the command fail.
- See `compile.csv`, `execution.csv`, `summary.json` and `artifacts/` for individual measurements and logs.
