# Register allocator paired benchmark

UTC: 2026-12-22T09:11:50.849949+00:00; backend cleanup: True; compilations per profile: 3.

Compile: **90/90**; MARS exact output and `ic`: **102/102**

Each row is LRU → graph; positive percentage means graph reduced the metric, negative means it increased. N/A for zero baseline or unmeasured outcome.

| Passes | Matched workloads / inputs | Static instructions | Static LW+SW | Dynamic instructions | Spill stores | Spill reloads | Sum median compile ms |
|---|---:|---:|---:|---:|---:|---:|---:|
| none | 15/17 | 790 → 790 (+0.00%) | 267 → 254 (+4.87%) | 3,339 → 3,060 (+8.36%) | 0 → 0 | 0 → 0 | 1,144.399 → 1,017.81 (+11.06%) |
| mem2reg | 15/17 | 665 → 665 (+0.00%) | 146 → 145 (+0.68%) | 2,919 → 2,683 (+8.08%) | 5 → 21 (-320.00%) | 5 → 21 (-320.00%) | 1,132.984 → 1,152.102 (-1.69%) |
| mem2reg+gvn | 15/17 | 659 → 660 (-0.15%) | 146 → 145 (+0.68%) | 2,865 → 2,630 (+8.20%) | 5 → 21 (-320.00%) | 5 → 21 (-320.00%) | 1,177.965 → 1,145.688 (+2.74%) |

## none

| Workload | Group | Static instructions | Static LW+SW | Dynamic instructions | Spill stores | Spill reloads |
|---|---|---:|---:|---:|---:|---:|
| arithmetic | phase2 | 21 → 23 (-9.52%) | 4 → 4 (+0.00%) | 22 → 24 (-9.09%) | 0 → 0 | 0 → 0 |
| branch_phi | phase2 | 26 → 27 (-3.85%) | 6 → 6 (+0.00%) | 51 → 51 (+0.00%) | 0 → 0 | 0 → 0 |
| loop_array | phase2 | 47 → 48 (-2.13%) | 14 → 14 (+0.00%) | 96 → 101 (-5.21%) | 0 → 0 | 0 → 0 |
| recursion | phase2 | 54 → 45 (+16.67%) | 15 → 13 (+13.33%) | 1,094 → 936 (+14.44%) | 0 → 0 | 0 → 0 |
| calls_static | phase2 | 39 → 42 (-7.69%) | 9 → 9 (+0.00%) | 60 → 63 (-5.00%) | 0 → 0 | 0 → 0 |
| short_circuit | phase2 | 34 → 39 (-14.71%) | 4 → 4 (+0.00%) | 18 → 19 (-5.56%) | 0 → 0 | 0 → 0 |
| scope | phase2 | 24 → 27 (-12.50%) | 4 → 4 (+0.00%) | 26 → 29 (-11.54%) | 0 → 0 | 0 → 0 |
| loop_control | phase2 | 35 → 38 (-8.57%) | 11 → 11 (+0.00%) | 139 → 145 (-4.32%) | 0 → 0 | 0 → 0 |
| comments_and_eof | phase2 | 14 → 16 (-14.29%) | 2 → 2 (+0.00%) | 15 → 17 (-13.33%) | 0 → 0 | 0 → 0 |
| repeated_expression | phase2 | 32 → 34 (-6.25%) | 10 → 10 (+0.00%) | 33 → 35 (-6.06%) | 0 → 0 | 0 → 0 |
| hot_loop | phase2 | 42 → 42 (+0.00%) | 16 → 16 (+0.00%) | 575 → 575 (+0.00%) | 0 → 0 | 0 → 0 |
| call_heavy | phase2 | 47 → 42 (+10.64%) | 18 → 15 (+16.67%) | 703 → 564 (+19.77%) | 0 → 0 | 0 → 0 |
| register_pressure | phase2 | 174 → 176 (-1.15%) | 56 → 56 (+0.00%) | 175 → 177 (-1.14%) | 0 → 0 | 0 → 0 |
| phi_parallel_swap | regalloc_stress | 48 → 50 (-4.17%) | 16 → 16 (+0.00%) | 178 → 182 (-2.25%) | 0 → 0 | 0 → 0 |
| cross_call_spill | regalloc_stress | 153 → 141 (+7.84%) | 82 → 74 (+9.76%) | 154 → 142 (+7.79%) | 0 → 0 | 0 → 0 |

Graph lower / equal / higher workload counts: mips_instructions: 3/1/11; mips_memory: 3/12/0; dynamic_instructions: 3/2/10.

## mem2reg

| Workload | Group | Static instructions | Static LW+SW | Dynamic instructions | Spill stores | Spill reloads |
|---|---|---:|---:|---:|---:|---:|
| arithmetic | phase2 | 13 → 13 (+0.00%) | 0 → 0 | 14 → 14 (+0.00%) | 0 → 0 | 0 → 0 |
| branch_phi | phase2 | 22 → 24 (-9.09%) | 3 → 3 (+0.00%) | 43 → 45 (-4.65%) | 0 → 0 | 0 → 0 |
| loop_array | phase2 | 44 → 45 (-2.27%) | 11 → 11 (+0.00%) | 88 → 93 (-5.68%) | 0 → 0 | 0 → 0 |
| recursion | phase2 | 51 → 42 (+17.65%) | 12 → 10 (+16.67%) | 991 → 875 (+11.71%) | 0 → 0 | 0 → 0 |
| calls_static | phase2 | 39 → 36 (+7.69%) | 7 → 5 (+28.57%) | 60 → 57 (+5.00%) | 0 → 0 | 0 → 0 |
| short_circuit | phase2 | 32 → 35 (-9.38%) | 2 → 2 (+0.00%) | 16 → 15 (+6.25%) | 0 → 0 | 0 → 0 |
| scope | phase2 | 18 → 21 (-16.67%) | 0 → 0 | 20 → 23 (-15.00%) | 0 → 0 | 0 → 0 |
| loop_control | phase2 | 33 → 36 (-9.09%) | 9 → 9 (+0.00%) | 131 → 137 (-4.58%) | 0 → 0 | 0 → 0 |
| comments_and_eof | phase2 | 11 → 12 (-9.09%) | 0 → 0 | 12 → 13 (-8.33%) | 0 → 0 | 0 → 0 |
| repeated_expression | phase2 | 22 → 22 (+0.00%) | 0 → 0 | 23 → 23 (+0.00%) | 0 → 0 | 0 → 0 |
| hot_loop | phase2 | 36 → 36 (+0.00%) | 10 → 10 (+0.00%) | 475 → 475 (+0.00%) | 0 → 0 | 0 → 0 |
| call_heavy | phase2 | 42 → 37 (+11.90%) | 13 → 10 (+23.08%) | 623 → 484 (+22.31%) | 0 → 0 | 0 → 0 |
| register_pressure | phase2 | 128 → 156 (-21.88%) | 10 → 36 (-260.00%) | 129 → 157 (-21.71%) | 5 → 18 (-260.00%) | 5 → 18 (-260.00%) |
| phi_parallel_swap | regalloc_stress | 43 → 45 (-4.65%) | 11 → 11 (+0.00%) | 162 → 166 (-2.47%) | 0 → 0 | 0 → 0 |
| cross_call_spill | regalloc_stress | 131 → 105 (+19.85%) | 58 → 38 (+34.48%) | 132 → 106 (+19.70%) | 0 → 3 | 0 → 3 |

Graph lower / equal / higher workload counts: mips_instructions: 4/3/8; mips_memory: 4/10/1; dynamic_instructions: 5/3/7.

## mem2reg+gvn

| Workload | Group | Static instructions | Static LW+SW | Dynamic instructions | Spill stores | Spill reloads |
|---|---|---:|---:|---:|---:|---:|
| arithmetic | phase2 | 11 → 12 (-9.09%) | 0 → 0 | 12 → 13 (-8.33%) | 0 → 0 | 0 → 0 |
| branch_phi | phase2 | 22 → 24 (-9.09%) | 3 → 3 (+0.00%) | 43 → 45 (-4.65%) | 0 → 0 | 0 → 0 |
| loop_array | phase2 | 44 → 45 (-2.27%) | 11 → 11 (+0.00%) | 88 → 93 (-5.68%) | 0 → 0 | 0 → 0 |
| recursion | phase2 | 51 → 42 (+17.65%) | 12 → 10 (+16.67%) | 991 → 875 (+11.71%) | 0 → 0 | 0 → 0 |
| calls_static | phase2 | 39 → 36 (+7.69%) | 7 → 5 (+28.57%) | 60 → 57 (+5.00%) | 0 → 0 | 0 → 0 |
| short_circuit | phase2 | 32 → 35 (-9.38%) | 2 → 2 (+0.00%) | 16 → 15 (+6.25%) | 0 → 0 | 0 → 0 |
| scope | phase2 | 18 → 21 (-16.67%) | 0 → 0 | 20 → 23 (-15.00%) | 0 → 0 | 0 → 0 |
| loop_control | phase2 | 33 → 36 (-9.09%) | 9 → 9 (+0.00%) | 131 → 137 (-4.58%) | 0 → 0 | 0 → 0 |
| comments_and_eof | phase2 | 11 → 12 (-9.09%) | 0 → 0 | 12 → 13 (-8.33%) | 0 → 0 | 0 → 0 |
| repeated_expression | phase2 | 20 → 20 (+0.00%) | 0 → 0 | 21 → 21 (+0.00%) | 0 → 0 | 0 → 0 |
| hot_loop | phase2 | 34 → 34 (+0.00%) | 10 → 10 (+0.00%) | 425 → 425 (+0.00%) | 0 → 0 | 0 → 0 |
| call_heavy | phase2 | 42 → 37 (+11.90%) | 13 → 10 (+23.08%) | 623 → 484 (+22.31%) | 0 → 0 | 0 → 0 |
| register_pressure | phase2 | 128 → 156 (-21.88%) | 10 → 36 (-260.00%) | 129 → 157 (-21.71%) | 5 → 18 (-260.00%) | 5 → 18 (-260.00%) |
| phi_parallel_swap | regalloc_stress | 43 → 45 (-4.65%) | 11 → 11 (+0.00%) | 162 → 166 (-2.47%) | 0 → 0 | 0 → 0 |
| cross_call_spill | regalloc_stress | 131 → 105 (+19.85%) | 58 → 38 (+34.48%) | 132 → 106 (+19.70%) | 0 → 3 | 0 → 3 |

Graph lower / equal / higher workload counts: mips_instructions: 4/2/9; mips_memory: 4/10/1; dynamic_instructions: 5/2/8.

## Failures

None.

## Interpretation limits

- Same source, inputs, middle-end passes, backend-cleanup setting and compiler binary within each pair. IR counts and hashes must match. Repetitions must preserve assembly hashes and counters.
- Only complete workload pairs enter totals. A failed input excludes its entire workload from that pass group's totals; failures remain visible and fail the command.
- MIPS counts are static instruction lines; MARS `ic` counts executed basic instructions, not execution time. Static LW/SW and spill counters are not dynamic memory accesses.
- LRU evictions and graph spilled virtual values are different events, not a common improvement metric. Both emitted spill store/reload counts are static; Phi slots and call saves are tracked separately. The two backends also differ in instruction selection, frame layout and register palette, so this measures the end-to-end backend strategy, not an isolated coloring algorithm.
- Wall-clock compiler measurements are sequential subprocess medians, including startup and file I/O. Pair order alternates; timings are machine-dependent and secondary to instruction counts. Runtime jobs are parallel only after compilation.
- Each pass group is reported separately. The suite is small and unweighted; do not generalize the aggregate to real applications. The 13 phase-2 workloads and two regalloc stress workloads are labelled separately.
