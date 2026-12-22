#!/usr/bin/env python3
"""Measure four compiler configurations on the same sources and MARS inputs."""
import argparse
import concurrent.futures
import csv
from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path
import re
import statistics
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tests"))
from mars_runner import prepare_mars

PROFILES = {
    "baseline": ("none", False),
    "mem2reg": ("mem2reg", False),
    "gvn": ("mem2reg+gvn", False),
    "full": ("mem2reg+gvn", True),
}
IR_KEYS = ("instructions", "loads", "stores", "allocas", "phis", "arithmetic")
COUNTERS = ("register_evictions", "spill_stores", "spill_reloads", "allocator_stack_loads",
            "elided_call_saves", "elided_call_restores", "elided_fallthrough_jumps")
STATIC_KEYS = tuple("ir_before_" + key for key in IR_KEYS) + tuple("ir_after_" + key for key in IR_KEYS) + (
    "mips_instructions", "mips_lw", "mips_sw", "mips_memory", *COUNTERS, "compile_ms_median")


def sha256(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def write_json(path, data):
    path.write_text(json.dumps(data, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")


def write_csv(path, rows, fields):
    with path.open("w", encoding="utf-8-sig", newline="") as stream:
        writer = csv.DictWriter(stream, fieldnames=fields, extrasaction="ignore")
        writer.writeheader()
        writer.writerows(rows)


def load_cases():
    cases = json.loads((ROOT / "tests/cases.json").read_text(encoding="utf-8"))["valid"]
    cases += json.loads((ROOT / "benchmarks/workloads.json").read_text(encoding="utf-8"))
    for case in cases:
        if "source_file" in case:
            case["source"] = (ROOT / "benchmarks" / case["source_file"]).read_text(encoding="utf-8")
    names = [case["name"] for case in cases]
    if len(names) != len(set(names)):
        raise ValueError("duplicate benchmark names")
    return cases


def assembly_metrics(path):
    in_text = False
    instructions = lw = sw = 0
    for line in path.read_text(encoding="utf-8", errors="replace").splitlines():
        line = line.split("#", 1)[0].strip()
        if line == ".text":
            in_text = True
            continue
        if line == ".data":
            in_text = False
            continue
        if not in_text or not line or line.startswith("."):
            continue
        line = re.sub(r"^[\w.$]+:\s*", "", line)
        if not line:
            continue
        op = line.split()[0].lower()
        instructions += 1
        lw += op == "lw"
        sw += op == "sw"
    if not instructions:
        raise ValueError("empty assembly text section")
    return dict(mips_instructions=instructions, mips_lw=lw, mips_sw=sw, mips_memory=lw+sw)


def validate_metrics(data, profile):
    passes, cleanup = PROFILES[profile]
    if data.get("schema_version") != 1 or data.get("passes") != passes or data.get("backend_cleanup") is not cleanup:
        raise ValueError("compiler metrics configuration does not match requested profile")
    row = {}
    for key in IR_KEYS:
        for stage in ("before", "after"):
            row[f"ir_{stage}_{key}"] = data[f"ir_{stage}"][key]
    for key in COUNTERS:
        row[key] = data[key]
    if any(not isinstance(value, int) or value < 0 for value in row.values()):
        raise ValueError("invalid compiler counters")
    if passes == "none" and data["ir_before"] != data["ir_after"]:
        raise ValueError("baseline IR changed despite disabled middle-end passes")
    if not cleanup and any(row[key] for key in COUNTERS if key.startswith("elided_")):
        raise ValueError("disabled backend cleanup still removed instructions")
    return row


def compile_profile(compiler, case, profile, out, repeats, timeout):
    passes, cleanup = PROFILES[profile]
    case_dir = out / "artifacts" / case["name"] / profile
    case_dir.mkdir(parents=True)
    row = {"workload": case["name"], "profile": profile, "passes": passes,
           "backend_cleanup": cleanup, "status": "failed", "error": "", "assembly": ""}
    times = []
    canonical = None
    try:
        for i in range(repeats):
            directory = case_dir / f"repeat-{i+1}"
            directory.mkdir()
            source = directory / "program.sy"
            source.write_bytes(case["source"].encode("utf-8"))
            assembly, diagnostics, dumps = directory / "program.s", directory / "errors.txt", directory / "ir"
            args = [str(compiler), str(source), "--passes", passes, "--backend-cleanup",
                    "on" if cleanup else "off", "-o", str(assembly), "--dump-dir", str(dumps),
                    "--error-file", str(diagnostics)]
            started = time.perf_counter()
            result = subprocess.run(args, cwd=directory, capture_output=True, text=True,
                                    encoding="utf-8", errors="replace", timeout=timeout)
            times.append((time.perf_counter() - started) * 1000)
            (directory / "compile.log").write_text(result.stdout + "\n--- stderr ---\n" + result.stderr, encoding="utf-8")
            if result.returncode or diagnostics.read_bytes():
                raise ValueError(f"compilation unsuccessful (exit {result.returncode}); see {directory}/compile.log")
            values = validate_metrics(json.loads((dumps / "metrics.json").read_text()), profile)
            values.update(assembly_metrics(assembly))
            if canonical is None:
                canonical = values
                row["assembly"] = str(assembly.relative_to(out))
            elif canonical != values:
                raise ValueError("static counters changed between identical compilations")
        row.update(canonical)
        row["compile_ms_median"] = round(statistics.median(times), 3)
        row["compile_ms_samples"] = times
        row["status"] = "passed"
    except (ValueError, KeyError, OSError, subprocess.TimeoutExpired) as exc:
        row["error"] = str(exc)
    return row


def execute_profile(prefix, case, row, run_index, sample, out, timeout):
    assembly = out / row["assembly"]
    result_dir = assembly.parent / f"input-{run_index+1}"
    result_dir.mkdir()
    data = {"workload": case["name"], "profile": row["profile"], "input_id": run_index+1,
            "status": "failed", "dynamic_instructions": None, "error": ""}
    (result_dir / "stdin.txt").write_text(sample["input"], encoding="utf-8")
    (result_dir / "expected.txt").write_text(sample["output"], encoding="utf-8")
    try:
        result = subprocess.run(prefix + ["nc", "me", "sm", "ae1", "se1", "ic", str(assembly)],
                                cwd=result_dir, input=sample["input"], capture_output=True, text=True,
                                encoding="utf-8", errors="replace", timeout=timeout)
        (result_dir / "stdout.txt").write_text(result.stdout, encoding="utf-8")
        (result_dir / "stderr.txt").write_text(result.stderr, encoding="utf-8")
        if result.returncode:
            raise ValueError(f"MARS exit {result.returncode}: {result.stderr.strip()}")
        if result.stdout != sample["output"]:
            raise ValueError(f"expected {sample['output']!r}, got {result.stdout!r}")
        # `ic` emits a single numeric counter on the message stream (`me` => stderr).
        counters = re.findall(r"^\s*([0-9]+)\s*$", result.stderr, re.MULTILINE)
        if len(counters) != 1 or int(counters[0]) <= 0:
            raise ValueError(f"missing/ambiguous MARS ic counter: {result.stderr!r}")
        data["dynamic_instructions"] = int(counters[0])
        data["status"] = "passed"
    except (ValueError, OSError, subprocess.TimeoutExpired) as exc:
        data["error"] = str(exc)
    return data


def summarize(compiles, executions, cases, compile_only):
    # Compare exactly the same workload/input set across every configuration.
    static_map = {(row["workload"], row["profile"]): row for row in compiles}
    dynamic_map = {(row["workload"], row["input_id"], row["profile"]): row for row in executions}
    common_cases = [case["name"] for case in cases if all(static_map.get((case["name"], p), {}).get("status") == "passed" for p in PROFILES)]
    common_runs = [(case["name"], i+1) for case in cases for i in range(len(case["runs"]))
                   if not compile_only and all(dynamic_map.get((case["name"], i+1, p), {}).get("status") == "passed" for p in PROFILES)]
    if not compile_only:
        validated_runs = set(common_runs)
        common_cases = [case["name"] for case in cases if case["name"] in common_cases and
                        all((case["name"], i+1) in validated_runs for i in range(len(case["runs"])))]
    totals = {}
    for profile in PROFILES:
        rows = [static_map[(name, profile)] for name in common_cases]
        totals[profile] = {key: round(sum(row[key] for row in rows), 3) for key in STATIC_KEYS} if rows else {}
        totals[profile]["dynamic_instructions"] = sum(dynamic_map[(name, i, profile)]["dynamic_instructions"] for name, i in common_runs) if common_runs else None
    metrics = ("ir_after_instructions", "ir_after_loads", "ir_after_stores", "mips_instructions", "mips_memory", "dynamic_instructions", "register_evictions", "spill_stores", "spill_reloads", "compile_ms_median")
    comparisons = []
    for first, second in (("baseline", "mem2reg"), ("mem2reg", "gvn"), ("gvn", "full"), ("baseline", "full")):
        comparison = {"from": first, "to": second, "metrics": {}}
        for key in metrics:
            a, b = totals[first].get(key), totals[second].get(key)
            comparison["metrics"][key] = {"before": a, "after": b,
                "reduction_percent": None if not a or b is None else round((a-b)*100/a, 2)}
        comparisons.append(comparison)
    return {"compile_passed": sum(x["status"] == "passed" for x in compiles), "compile_total": len(compiles),
            "execution_passed": sum(x["status"] == "passed" for x in executions), "execution_total": len(executions),
            "execution_skipped": compile_only, "common_workloads": common_cases, "common_inputs": [list(x) for x in common_runs],
            "totals": totals, "comparisons": comparisons}


def markdown_report(summary, meta, compiles, executions):
    def fmt(value):
        return "N/A" if value is None else f"{value:,}"
    lines = ["# SysY compiler optimization benchmark", "", f"Generated: {meta['timestamp_utc']}", "",
             f"Compile checks: **{summary['compile_passed']}/{summary['compile_total']}**.",
             f"MARS output + dynamic instruction checks: **{summary['execution_passed']}/{summary['execution_total']}**" + (" (SKIPPED: compile-only)." if summary['execution_skipped'] else "."),
             f"Common successful static workloads: {len(summary['common_workloads'])}; common successful runtime inputs: {len(summary['common_inputs'])}.", "",
             "## Configuration totals (matched workload/input sets)", "",
             "| Profile | IR instructions | IR load/store | MIPS instructions | MIPS LW/SW | Dynamic instructions | LRU evictions | Spill stores/reloads | Sum of median compile ms |", "|---|---:|---:|---:|---:|---:|---:|---:|---:|"]
    for p, s in summary["totals"].items():
        ir_memory = s.get("ir_after_loads", 0) + s.get("ir_after_stores", 0) if "ir_after_loads" in s else None
        lines.append(f"| {p} | {fmt(s.get('ir_after_instructions'))} | {fmt(ir_memory)} | {fmt(s.get('mips_instructions'))} | {fmt(s.get('mips_memory'))} | {fmt(s.get('dynamic_instructions'))} | {fmt(s.get('register_evictions'))} | {fmt(s.get('spill_stores'))}/{fmt(s.get('spill_reloads'))} | {fmt(s.get('compile_ms_median'))} |")
    lines += ["", "## Sequential ablation", "", "Positive percentages indicate a reduction; negative values indicate an increase. Zero baselines are N/A.", "", "| Comparison | IR instructions | MIPS instructions | MIPS LW/SW | Dynamic instructions |", "|---|---:|---:|---:|---:|"]
    for pair in summary["comparisons"]:
        def percent(key):
            n = pair["metrics"][key]["reduction_percent"]
            return "N/A" if n is None else f"{n:.2f}%"
        lines.append(f"| {pair['from']} → {pair['to']} | {percent('ir_after_instructions')} | {percent('mips_instructions')} | {percent('mips_memory')} | {percent('dynamic_instructions')} |")
    lines += ["", "## Failures", ""]
    failures = [x for x in compiles + executions if x["status"] != "passed"]
    lines += [f"- {x['workload']} / {x['profile']}: {x['error'].replace(chr(10), ' ')}" for x in failures] or ["None."]
    lines += ["", "## Measurement notes", "", "- IR counts exclude labels and count SSA phi instructions once before lowering. Basic-block preparation remains enabled in all profiles.", "- MIPS static counts count emitted assembly instruction lines; LW/SW are static memory instructions, not dynamic accesses.", "- Dynamic instructions use MARS `ic` after successful assembly/execution and exact stdout comparison (including pseudoinstruction expansion). Not wall-clock execution time.", "- Evictions, spill stores, and spill reloads count compile-time allocator events; reload counts cover allocator-generated reloads only.", "- Compile time is median elapsed subprocess wall time per case over repeated compilations, including startup, dump I/O, and MIPS emission; totals sum those medians.", "- Aggregate deltas use the intersection of successful workloads/inputs across all profiles. In full mode a workload must pass every runtime input in every profile to contribute to static aggregates. Failures are retained in CSV/JSON and make the command fail.", "- See `compile.csv`, `execution.csv`, `summary.json` and `artifacts/` for individual measurements and logs.", ""]
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", required=True, type=Path)
    parser.add_argument("--mars-jar", type=Path, default=os.getenv("MARS_JAR"))
    parser.add_argument("--java", default=os.getenv("MARS_JAVA", "java"))
    parser.add_argument("--javac", default=os.getenv("MARS_JAVAC"))
    parser.add_argument("--compile-only", action="store_true")
    parser.add_argument("--repeats", type=int, default=3)
    parser.add_argument("--jobs", type=int, default=4, help="parallel MARS runs; compiler timings remain sequential")
    parser.add_argument("--timeout", type=int, default=30)
    parser.add_argument("--output", type=Path)
    parser.add_argument("--output-root", type=Path, default=ROOT / "build/benchmarks",
                        help="parent of the automatic timestamped output directory")
    args = parser.parse_args()
    if min(args.repeats, args.jobs, args.timeout) < 1:
        parser.error("repeats, jobs and timeout must be positive")
    compiler = args.compiler.resolve()
    if not compiler.is_file():
        parser.error(f"compiler not found: {compiler}")
    if not args.compile_only and (not args.mars_jar or not Path(args.mars_jar).is_file()):
        parser.error("provide --mars-jar (or select --compile-only explicitly)")
    stamp = datetime.now(timezone.utc)
    out = (args.output or args.output_root / stamp.strftime("%Y%m%dT%H%M%S%fZ")).resolve()
    if out.exists() and (not out.is_dir() or any(out.iterdir())):
        parser.error(f"output must be a fresh/empty directory: {out}")
    out.mkdir(parents=True, exist_ok=True)
    try:
        prefix = None if args.compile_only else prepare_mars(args.java, args.mars_jar, out / "mars-helper", args.javac)
        cases = load_cases()
    except (ValueError, OSError, subprocess.TimeoutExpired) as exc:
        parser.error(str(exc))
    meta = {"timestamp_utc": stamp.isoformat(), "compiler_sha256": sha256(compiler),
            "mars_sha256": None if args.compile_only else sha256(args.mars_jar),
            "repeats": args.repeats, "mars_jobs": args.jobs, "profiles": PROFILES,
            "workloads": [{"name": c["name"], "sha256": hashlib.sha256(c["source"].encode()).hexdigest(), "runs": c["runs"]} for c in cases]}
    compiles, executions = [], []
    for case in cases:
        for profile in PROFILES:
            row = compile_profile(compiler, case, profile, out, args.repeats, args.timeout)
            compiles.append(row)
            print(f"COMPILE {row['status'].upper()} {case['name']} / {profile}", flush=True)
    if prefix:
        jobs = []
        for case in cases:
            for row in (r for r in compiles if r["workload"] == case["name"]):
                for i, sample in enumerate(case["runs"]):
                    if row["status"] == "passed":
                        jobs.append((case, row, i, sample))
                    else:
                        executions.append({"workload": case["name"], "profile": row["profile"], "input_id": i+1, "status": "failed", "dynamic_instructions": None, "error": "compile failed"})
        with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as executor:
            futures = [executor.submit(execute_profile, prefix, *job, out, args.timeout) for job in jobs]
            for future in concurrent.futures.as_completed(futures):
                row = future.result()
                executions.append(row)
                print(f"MARS {row['status'].upper()} {row['workload']} / {row['profile']} / input {row['input_id']}", flush=True)
        executions.sort(key=lambda r: (r["workload"], list(PROFILES).index(r["profile"]), r["input_id"]))
    summary = summarize(compiles, executions, cases, args.compile_only)
    write_json(out / "summary.json", {"metadata": meta, **summary, "compile_results": compiles, "execution_results": executions})
    write_csv(out / "compile.csv", compiles, ("workload", "profile", "passes", "backend_cleanup", "status", *STATIC_KEYS, "assembly", "error"))
    write_csv(out / "execution.csv", executions, ("workload", "profile", "input_id", "status", "dynamic_instructions", "error"))
    (out / "report.md").write_text(markdown_report(summary, meta, compiles, executions), encoding="utf-8")
    print(f"Compile: {summary['compile_passed']}/{summary['compile_total']}; MARS: {summary['execution_passed']}/{summary['execution_total']}" + (" (SKIPPED)" if args.compile_only else ""))
    print(f"Report: {out / 'report.md'}")
    return int(summary["compile_passed"] != summary["compile_total"] or summary["execution_passed"] != summary["execution_total"])


if __name__ == "__main__":
    raise SystemExit(main())
