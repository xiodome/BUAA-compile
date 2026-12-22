#!/usr/bin/env python3
"""Paired LRU/graph experiment. Hold the middle-end and cleanup fixed in each pair."""
import argparse
from concurrent.futures import ThreadPoolExecutor, as_completed
from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path
import platform
import statistics
import subprocess
import time

from run_benchmarks import (ROOT, IR_KEYS, COUNTERS, assembly_metrics, execute_profile,
                            load_cases, prepare_mars, sha256, write_csv, write_json)
from run_regalloc_tests import EXTRA, GRAPH_KEYS

MODES = ("none", "mem2reg", "mem2reg+gvn")
STRATEGIES = ("lru", "graph")
IR_FIELDS = tuple(f"ir_{stage}_{key}" for stage in ("before", "after") for key in IR_KEYS)
MEASURE_FIELDS = ("mips_instructions", "mips_lw", "mips_sw", "mips_memory", *COUNTERS, *GRAPH_KEYS)
PAIR_METRICS = ("mips_instructions", "mips_memory", "spill_stores", "spill_reloads", "compile_ms_median", "dynamic_instructions")
COMPILE_FIELDS = ("workload", "profile", "passes", "regalloc", "backend_cleanup", "status", *IR_FIELDS,
                  *MEASURE_FIELDS, "compile_ms_median", "compile_ms_samples", "assembly_sha256", "ir_sha256", "assembly", "error")
EXEC_FIELDS = ("workload", "profile", "passes", "regalloc", "input_id", "status", "dynamic_instructions", "error")


def workloads():
    # Reuse the accepted phase-2 set; separately identify targeted stress tests.
    cases = load_cases()
    for c in cases:
        c["group"] = "phase2"
    cases.extend({**c, "group": "regalloc_stress"} for c in EXTRA
                 if c["name"] in {"phi_parallel_swap", "cross_call_spill"})
    return cases


def profile(mode, strategy):
    return f"{mode}-{strategy}"


def require(condition, message):
    if not condition:
        raise ValueError(message)


def validate_metrics(metrics, mode, strategy, cleanup):
    require(metrics.get("schema_version") == 1 and metrics.get("passes") == mode and
            metrics.get("regalloc") == strategy and metrics.get("backend_cleanup") is cleanup,
            "actual compiler configuration differs from requested configuration")
    results = {f"ir_{stage}_{key}": metrics[f"ir_{stage}"][key]
               for stage in ("before", "after") for key in IR_KEYS}
    results.update({key: metrics[key] for key in (*COUNTERS, *GRAPH_KEYS)})
    require(all(type(v) is int and v >= 0 for v in results.values()), "invalid compiler metric")
    if mode == "none":
        require(metrics["ir_before"] == metrics["ir_after"], "IR changed with passes disabled")
    if not cleanup:
        require(not any(results[k] for k in COUNTERS if k.startswith("elided_")), "cleanup was disabled")
    if strategy == "lru":
        require(not any(results[k] for k in GRAPH_KEYS), "LRU unexpectedly emitted graph metrics")
    else:
        require(results["register_evictions"] == 0 and results["elided_call_saves"] == 0 and
                results["elided_call_restores"] == 0, "graph used LRU-only operations")
        require(results["graph_callee_save_stores"] == results["graph_callee_save_restores"], "unbalanced callee saves")
    return results


def compile_once(compiler, case, mode, strategy, cleanup, directory, timeout):
    directory.mkdir(parents=True)
    source, assembly, dumps, diagnostics = (directory / n for n in ("program.sy", "program.s", "ir", "errors.txt"))
    source.write_bytes(case["source"].encode("utf-8"))
    cmd = [str(compiler), str(source), "--passes", mode, "--regalloc", strategy,
           "--backend-cleanup", "on" if cleanup else "off", "-o", str(assembly),
           "--dump-dir", str(dumps), "--error-file", str(diagnostics)]
    start = time.perf_counter()
    p = subprocess.run(cmd, cwd=directory, capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=timeout)
    elapsed = 1000 * (time.perf_counter() - start)
    (directory / "compile.log").write_text(p.stdout + "\n--- stderr ---\n" + p.stderr, encoding="utf-8")
    require(p.returncode == 0 and not diagnostics.read_bytes(), f"compile failed (exit {p.returncode})")
    values = validate_metrics(json.loads((dumps / "metrics.json").read_text(encoding="utf-8")), mode, strategy, cleanup)
    values.update(assembly_metrics(assembly))
    # Hash the actual pre-backend IR, not just instruction totals. Different output
    # paths are not embedded in these dumps. No optional analysis dump is requested.
    ir_files = ["llvm_ir.txt", "mid_end.txt"] + (["mem2reg.txt"] if mode != "none" else [])
    ir_hashes = {name: sha256(dumps / name) for name in ir_files}
    values.update(assembly_sha256=sha256(assembly), ir_sha256=ir_hashes)
    return values, elapsed, assembly


def compile_pair(compiler, case, mode, cleanup, out, repeats, timeout, offset):
    rows = {s: {"workload": case["name"], "profile": profile(mode, s), "passes": mode,
                "regalloc": s, "backend_cleanup": cleanup, "status": "failed", "error": "", "assembly": "",
                "compile_ms_samples": []} for s in STRATEGIES}
    canonical = {}
    # Sequential, alternate the ordering within each pair to reduce warm-cache bias.
    for i in range(repeats):
        order = STRATEGIES if (i + offset) % 2 == 0 else STRATEGIES[::-1]
        for s in order:
            row = rows[s]
            if row["error"]:
                continue
            directory = out / "artifacts" / case["name"] / row["profile"] / f"repeat-{i+1}"
            try:
                values, elapsed, assembly = compile_once(compiler, case, mode, s, cleanup, directory, timeout)
                if s not in canonical:
                    canonical[s] = values
                    row["assembly"] = str(assembly.relative_to(out))
                else:
                    require(canonical[s] == values, "instruction counts, metrics or assembly/IR hashes changed between repetitions")
                row["compile_ms_samples"].append(elapsed)
            except (ValueError, KeyError, OSError, subprocess.SubprocessError) as exc:
                row["error"] = f"{directory.relative_to(out)}: {exc}"
    for s, row in rows.items():
        if not row["error"] and len(row["compile_ms_samples"]) == repeats:
            row.update(canonical[s])
            row["compile_ms_median"] = round(statistics.median(row["compile_ms_samples"]), 3)
            row["status"] = "passed"
    if all(r["status"] == "passed" for r in rows.values()):
        # Fail the pair if the input to MIPS generation was not identical.
        if (any(rows["lru"][k] != rows["graph"][k] for k in IR_FIELDS) or
                rows["lru"]["ir_sha256"] != rows["graph"]["ir_sha256"]):
            for row in rows.values():
                row.update(status="failed", error="LRU and graph middle-end IR differs; comparison invalid")
    return list(rows.values())


def delta(a, b):
    return {"lru": a, "graph": b, "reduction_percent": None if a in (None, 0) or b is None else round(100 * (a-b)/a, 2)}


def summarize(compiles, executions, cases, compile_only, modes):
    static = {(r["workload"], r["passes"], r["regalloc"]): r for r in compiles}
    dynamic = {(r["workload"], r["passes"], r["regalloc"], r["input_id"]): r for r in executions}
    require(len(static) == len(compiles) and len(dynamic) == len(executions), "duplicate result keys")
    groups = {}
    for mode in modes:
        comparisons, totals, wins = [], {}, {}
        matched_inputs, matched_cases = [], []
        for c in cases:
            name = c["name"]
            rs = [static.get((name, mode, s), {}) for s in STRATEGIES]
            compile_ok = all(r.get("status") == "passed" for r in rs)
            inputs = [] if compile_only else [[dynamic.get((name, mode, s, i+1), {}) for s in STRATEGIES]
                                             for i in range(len(c["runs"]))]
            complete = compile_ok and (compile_only or all(all(r.get("status") == "passed" for r in pair) for pair in inputs))
            if not complete:
                comparisons.append({"workload": name, "group": c["group"], "status": "unmatched"})
                continue
            matched_cases.append(name)
            matched_inputs.extend([name, i+1] for i in range(len(inputs)))
            stats = {k: delta(rs[0][k], rs[1][k]) for k in PAIR_METRICS if k != "dynamic_instructions"}
            stats["dynamic_instructions"] = delta(*[sum(pair[j]["dynamic_instructions"] for pair in inputs)
                                                     if inputs else None for j in range(2)])
            comparisons.append({"workload": name, "group": c["group"], "status": "matched", "metrics": stats})
        for s in STRATEGIES:
            rows = [static[(name, mode, s)] for name in matched_cases]
            totals[s] = {key: round(sum(r[key] for r in rows), 3) for key in (*IR_FIELDS, *MEASURE_FIELDS, "compile_ms_median")} if rows else {}
            totals[s]["dynamic_instructions"] = sum(dynamic[(name, mode, s, i)]["dynamic_instructions"] for name, i in matched_inputs) if matched_inputs else None
        total_delta = {k: delta(totals["lru"].get(k), totals["graph"].get(k)) for k in PAIR_METRICS}
        for k in ("mips_instructions", "mips_memory", "dynamic_instructions"):
            pairs = [r["metrics"][k] for r in comparisons if r["status"] == "matched" and r["metrics"][k]["lru"] is not None]
            wins[k] = {"lower": sum(p["graph"] < p["lru"] for p in pairs), "equal": sum(p["graph"] == p["lru"] for p in pairs),
                       "higher": sum(p["graph"] > p["lru"] for p in pairs)}
        groups[mode] = {"matched_workloads": matched_cases, "matched_inputs": matched_inputs, "totals": totals,
                        "comparison": total_delta, "workload_comparisons": comparisons, "graph_wins": wins}
    compile_total = len(cases) * len(modes) * len(STRATEGIES)
    execution_total = 0 if compile_only else sum(len(c["runs"]) for c in cases) * len(modes) * len(STRATEGIES)
    return {"compile_passed": sum(r["status"] == "passed" for r in compiles), "compile_total": compile_total,
            "execution_passed": sum(r["status"] == "passed" for r in executions), "execution_total": execution_total,
            "execution_skipped": compile_only, "by_pass": groups}


def report(summary, meta, compiles, executions):
    def fmt(v):
        return "N/A" if v is None else f"{v:,}"
    def pair(p):
        pct = p["reduction_percent"]
        return f"{fmt(p['lru'])} → {fmt(p['graph'])}" + (f" ({pct:+.2f}%)" if pct is not None else "")
    lines = ["# Register allocator paired benchmark", "", f"UTC: {meta['timestamp_utc']}; backend cleanup: {meta['backend_cleanup']}; compilations per profile: {meta['repeats']}.", "",
             f"Compile: **{summary['compile_passed']}/{summary['compile_total']}**; MARS exact output and `ic`: **{summary['execution_passed']}/{summary['execution_total']}**" + (" (SKIPPED)" if summary['execution_skipped'] else ""), "",
             "Each row is LRU → graph; positive percentage means graph reduced the metric, negative means it increased. N/A for zero baseline or unmeasured outcome.", "",
             "| Passes | Matched workloads / inputs | Static instructions | Static LW+SW | Dynamic instructions | Spill stores | Spill reloads | Sum median compile ms |", "|---|---:|---:|---:|---:|---:|---:|---:|"]
    for mode, group in summary["by_pass"].items():
        m = group["comparison"]
        lines.append(f"| {mode} | {len(group['matched_workloads'])}/{len(group['matched_inputs'])} | " + " | ".join(pair(m[k]) for k in ("mips_instructions", "mips_memory", "dynamic_instructions", "spill_stores", "spill_reloads", "compile_ms_median")) + " |")
    for mode, group in summary["by_pass"].items():
        lines.extend(["", f"## {mode}", "", "| Workload | Group | Static instructions | Static LW+SW | Dynamic instructions | Spill stores | Spill reloads |", "|---|---|---:|---:|---:|---:|---:|"])
        for r in group["workload_comparisons"]:
            values = " | ".join(pair(r["metrics"][k]) for k in ("mips_instructions", "mips_memory", "dynamic_instructions", "spill_stores", "spill_reloads")) if r["status"] == "matched" else "UNMATCHED | - | - | - | -"
            lines.append(f"| {r['workload']} | {r['group']} | {values} |")
        lines.extend(["", "Graph lower / equal / higher workload counts: " + "; ".join(f"{k}: {v['lower']}/{v['equal']}/{v['higher']}" for k, v in group["graph_wins"].items()) + "."])
    lines += ["", "## Failures", ""]
    lines += [f"- {r['workload']} / {r['profile']}" + (f" / input {r['input_id']}" if "input_id" in r else "") + f": {r['error'].replace(chr(10), ' ')}" for r in compiles + executions if r["status"] != "passed"] or ["None."]
    lines += ["", "## Interpretation limits", "", "- Same source, inputs, middle-end passes, backend-cleanup setting and compiler binary within each pair. IR counts and hashes must match. Repetitions must preserve assembly hashes and counters.", "- Only complete workload pairs enter totals. A failed input excludes its entire workload from that pass group's totals; failures remain visible and fail the command.", "- MIPS counts are static instruction lines; MARS `ic` counts executed basic instructions, not execution time. Static LW/SW and spill counters are not dynamic memory accesses.", "- LRU evictions and graph spilled virtual values are different events, not a common improvement metric. Both emitted spill store/reload counts are static; Phi slots and call saves are tracked separately. The two backends also differ in instruction selection, frame layout and register palette, so this measures the end-to-end backend strategy, not an isolated coloring algorithm.", "- Wall-clock compiler measurements are sequential subprocess medians, including startup and file I/O. Pair order alternates; timings are machine-dependent and secondary to instruction counts. Runtime jobs are parallel only after compilation.", "- Each pass group is reported separately. The suite is small and unweighted; do not generalize the aggregate to real applications. The 13 phase-2 workloads and two regalloc stress workloads are labelled separately.", ""]
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", required=True, type=Path)
    parser.add_argument("--mars-jar", type=Path, default=os.getenv("MARS_JAR"))
    parser.add_argument("--java", default=os.getenv("MARS_JAVA", "java"))
    parser.add_argument("--javac", default=os.getenv("MARS_JAVAC"))
    parser.add_argument("--compile-only", action="store_true")
    parser.add_argument("--passes", choices=(*MODES, "all"), default="all")
    parser.add_argument("--backend-cleanup", choices=("on", "off"), default="on")
    parser.add_argument("--repeats", type=int, default=3)
    parser.add_argument("--jobs", type=int, default=4)
    parser.add_argument("--timeout", type=int, default=60)
    parser.add_argument("--output", type=Path)
    parser.add_argument("--output-root", type=Path, default=ROOT / "build/regalloc-benchmarks")
    args = parser.parse_args()
    compiler = args.compiler.resolve()
    if not compiler.is_file() or min(args.repeats, args.jobs, args.timeout) < 1:
        parser.error("existing compiler and positive repeats/jobs/timeout required")
    if not args.compile_only and (not args.mars_jar or not Path(args.mars_jar).is_file()):
        parser.error("provide an existing --mars-jar or explicitly use --compile-only")
    stamp = datetime.now(timezone.utc)
    out = (args.output or args.output_root / stamp.strftime("%Y%m%dT%H%M%S%fZ")).resolve()
    if out.exists() and (not out.is_dir() or any(out.iterdir())):
        parser.error(f"output directory must be fresh or empty: {out}")
    out.mkdir(parents=True, exist_ok=True)
    cases = workloads()
    modes = MODES if args.passes == "all" else (args.passes,)
    cleanup = args.backend_cleanup == "on"
    try:
        prefix = None if args.compile_only else prepare_mars(args.java, args.mars_jar, out / "mars-helper", args.javac)
    except (ValueError, OSError, subprocess.SubprocessError) as exc:
        parser.error(str(exc))
    meta = {"timestamp_utc": stamp.isoformat(), "compiler_sha256": sha256(compiler),
            "mars_sha256": sha256(args.mars_jar) if prefix else None, "platform": platform.platform(),
            "python_version": platform.python_version(), "repeats": args.repeats, "mars_jobs": args.jobs,
            "passes": modes, "backend_cleanup": cleanup, "strategies": STRATEGIES,
            "workloads": [{"name": c["name"], "group": c["group"], "sha256": hashlib.sha256(c["source"].encode()).hexdigest(), "runs": c["runs"]} for c in cases]}
    compiles, executions = [], []
    for ci, case in enumerate(cases):
        for mi, mode in enumerate(modes):
            rows = compile_pair(compiler, case, mode, cleanup, out, args.repeats, args.timeout, ci+mi)
            compiles.extend(rows)
            for r in rows:
                print(f"COMPILE {r['status'].upper()} {r['workload']} / {r['profile']}" + (f": {r['error']}" if r['error'] else ""), flush=True)
    if prefix:
        jobs = []
        case_by_name = {c["name"]: c for c in cases}
        for row in compiles:
            case = case_by_name[row["workload"]]
            for i, sample in enumerate(case["runs"]):
                if row["status"] == "passed":
                    jobs.append((case, row, i, sample))
                else:
                    executions.append({"workload": row["workload"], "profile": row["profile"], "passes": row["passes"], "regalloc": row["regalloc"],
                                       "input_id": i+1, "status": "failed", "dynamic_instructions": None, "error": "compile failed"})
        with ThreadPoolExecutor(max_workers=args.jobs) as pool:
            futures = {pool.submit(execute_profile, prefix, *job, out, args.timeout): job[1] for job in jobs}
            for future in as_completed(futures):
                r = future.result()
                row = futures[future]
                r.update(passes=row["passes"], regalloc=row["regalloc"])
                executions.append(r)
                print(f"MARS {r['status'].upper()} {r['workload']} / {r['profile']} / input {r['input_id']}" + (f": {r['error']}" if r['error'] else ""), flush=True)
        executions.sort(key=lambda r: (r["workload"], modes.index(r["passes"]), STRATEGIES.index(r["regalloc"]), r["input_id"]))
    summary = summarize(compiles, executions, cases, args.compile_only, modes)
    write_json(out / "summary.json", {"metadata": meta, **summary, "compile_results": compiles, "execution_results": executions})
    write_csv(out / "compile.csv", compiles, COMPILE_FIELDS)
    write_csv(out / "execution.csv", executions, EXEC_FIELDS)
    (out / "report.md").write_text(report(summary, meta, compiles, executions), encoding="utf-8")
    print(f"Compile: {summary['compile_passed']}/{summary['compile_total']}; MARS: {summary['execution_passed']}/{summary['execution_total']}" + (" (SKIPPED)" if args.compile_only else ""), flush=True)
    print(f"Report: {out / 'report.md'}", flush=True)
    return int(summary["compile_passed"] != summary["compile_total"] or summary["execution_passed"] != summary["execution_total"])


if __name__ == "__main__":
    raise SystemExit(main())
