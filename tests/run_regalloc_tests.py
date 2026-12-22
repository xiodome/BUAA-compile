#!/usr/bin/env python3
"""Exercise the real graph and LRU MIPS backends with identical IR and inputs."""
import argparse
from concurrent.futures import ThreadPoolExecutor
import json
import os
from pathlib import Path
import subprocess
import tempfile

from mars_runner import prepare_mars
from run_graph_color_tests import MODES, load_cases
from run_tests import check, expect_exit


EXTRA = [
    {"name": "phi_parallel_swap", "source": 'int main(){int a=getint(),b=getint(),n=getint(),i;for(i=0;i<n;i=i+1){int t=a;a=b;b=t;}printf("%d %d\\n",a,b);return 0;}',
     "runs": [{"input": "7\n9\n3\n", "output": "9 7\n"}, {"input": "7\n9\n4\n", "output": "7 9\n"}]},
    {"name": "array_call", "source": 'int g[3]={4,5,6};int sum(int a[],int n){if(n==0){return 0;}return a[n-1]+sum(a,n-1);}int main(){int b[3]={1,2,3};printf("%d %d\\n",sum(g,3),sum(b,3));return 0;}',
     "runs": [{"input": "", "output": "15 6\n"}]},
    {"name": "cross_call_spill", "source": 'int f(int a,int b,int c,int d,int e,int f,int g,int h,int i,int j){return a+b+c+d+e+f+g+h+i+j;}int bump(int n){return n+1;}int main(){' +
        ''.join(f'int v{k}=getint();' for k in range(10)) + 'int x=bump(10);printf("%d\\n",x+f(' + ','.join(f'v{k}' for k in range(10)) + '));return 0;}',
     "runs": [{"input": ''.join(f'{k}\n' for k in range(1,11)), "output": "66\n"}]},
    {"name": "large_frame", "source": 'int main(){int a[9000];int i=getint();a[i]=123;printf("%d\\n",a[i]);return 0;}',
     "runs": [{"input": "8999\n", "output": "123\n"}]},
]
GRAPH_KEYS = ("graph_colored_values", "graph_spilled_values", "graph_callee_save_stores",
              "graph_callee_save_restores", "graph_phi_stores", "graph_phi_loads")


def run(args, cwd, stdin=""):
    return subprocess.run([str(a) for a in args], cwd=cwd, input=stdin,
                          capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=40)


def compile_case(compiler, case, mode, strategy, directory, cleanup="on", extra_flags=()):
    directory.mkdir(parents=True)
    source = directory / "program.sy"
    source.write_bytes(case["source"].encode("utf-8"))
    assembly, dumps, errors = directory / "program.s", directory / "ir", directory / "errors.txt"
    args = [compiler, source, "--passes", mode, "--backend-cleanup", cleanup,
            "-o", assembly, "--dump-dir", dumps, "--error-file", errors]
    if strategy:
        args += ["--regalloc", strategy]
    args += list(extra_flags)
    p = run(args, directory)
    expect_exit(p, 0)
    check(not errors.read_bytes(), "unexpected source diagnostics")
    metrics = json.loads((dumps / "metrics.json").read_text())
    check(metrics["passes"] == mode and metrics["regalloc"] == (strategy or "lru"), "wrong selected configuration")
    check(metrics["backend_cleanup"] == (cleanup == "on"), "wrong cleanup mode")
    check(all(isinstance(metrics[k], int) and metrics[k] >= 0 for k in GRAPH_KEYS), "invalid graph counters")
    text = assembly.read_text(encoding="utf-8", errors="replace")
    check(".text" in text and "main:" in text, "invalid assembly")
    if strategy == "graph":
        check(metrics["register_evictions"] == 0 and metrics["elided_call_saves"] == 0, "graph used LRU state")
        check(metrics["graph_callee_save_stores"] == metrics["graph_callee_save_restores"], "unbalanced callee saves")
        if "--dump-regalloc" in extra_flags:
            plan = json.loads((dumps / "regalloc.json").read_text())
            funcs = plan["functions"]
            check(metrics["graph_spilled_values"] == sum(f["spill_count"] for f in funcs), "spill plan differs from emission")
            check(metrics["graph_colored_values"] == sum(f["vertex_count"] - f["spill_count"] for f in funcs), "color plan differs from emission")
        if metrics["graph_spilled_values"]:
            check(metrics["spill_stores"] > 0 and metrics["spill_reloads"] > 0, "spill plan was not materialized")
    else:
        check(not any(metrics[k] for k in GRAPH_KEYS), "LRU generated graph statistics")
    return assembly, metrics


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", type=Path, required=True)
    parser.add_argument("--mars-jar", type=Path)
    parser.add_argument("--java", default=os.getenv("MARS_JAVA", "java"))
    parser.add_argument("--javac", default=os.getenv("MARS_JAVAC"))
    parser.add_argument("--jobs", type=int, default=4)
    args = parser.parse_args()
    compiler = args.compiler.resolve()
    if not compiler.is_file() or args.jobs < 1:
        parser.error("existing compiler and positive job count required")
    cases = load_cases()
    jobs = [(c, mode, strategy, "on") for c in cases for mode in MODES for strategy in ("lru", "graph")]
    jobs += [(c, mode, "graph", "on") for c in EXTRA for mode in MODES]
    jobs += [(EXTRA[0], "mem2reg+gvn", "graph", "off")]
    compile_ok = mars_ok = failures = 0
    metrics_by_key = {}
    with tempfile.TemporaryDirectory(prefix="compiler-regalloc-") as temp:
        root = Path(temp)
        prefix = prepare_mars(args.java, args.mars_jar, root / "mars-helper", args.javac) if args.mars_jar else None

        def job(task):
            case, mode, strategy, cleanup = task
            label = f"{case['name']}/{mode}/{strategy}/{cleanup}"
            directory = root / label
            try:
                asm, metrics = compile_case(compiler, case, mode, strategy, directory, cleanup,
                                            ("--dump-regalloc",) if strategy == "graph" else ())
            except (AssertionError, OSError, ValueError, KeyError, subprocess.TimeoutExpired) as exc:
                return label, None, 0, [f"compile: {exc}"]
            errors, count = [], 0
            if prefix:
                for i, sample in enumerate(case["runs"]):
                    try:
                        p = run([*prefix, "nc", "me", "sm", "ae1", "se1", asm], directory, sample["input"])
                        expect_exit(p, 0)
                        check(p.stdout == sample["output"], f"expected {sample['output']!r}; got {p.stdout!r}; {p.stderr}")
                        count += 1
                    except (AssertionError, OSError, subprocess.TimeoutExpired) as exc:
                        errors.append(f"MARS sample {i}: {exc}")
            return label, metrics, count, errors

        with ThreadPoolExecutor(max_workers=args.jobs) as pool:
            for label, metrics, count, errors in pool.map(job, jobs):
                compile_ok += metrics is not None
                mars_ok += count
                if metrics is not None:
                    metrics_by_key[label] = metrics
                failures += bool(errors)
                print(f"{'FAIL' if errors else 'PASS'} {label} ({count} MARS runs)" +
                      ("\n" + "\n".join(errors) if errors else ""), flush=True)
        if not failures:
            for c in cases:
                for mode in MODES:
                    a = metrics_by_key[f"{c['name']}/{mode}/lru/on"]
                    b = metrics_by_key[f"{c['name']}/{mode}/graph/on"]
                    check(a["ir_before"] == b["ir_before"] and a["ir_after"] == b["ir_after"], "allocator altered IR")
            pressure = metrics_by_key["cross_call_spill/mem2reg+gvn/graph/on"]
            check(pressure["graph_spilled_values"] > 0 and pressure["spill_reloads"] > 0, "cross-call spill not exercised")
            phi = metrics_by_key["phi_parallel_swap/mem2reg+gvn/graph/on"]
            check(phi["graph_phi_stores"] > 0 and phi["graph_phi_loads"] > 0, "Phi transfer not exercised")
            recursive = metrics_by_key["recursion/mem2reg+gvn/graph/on"]
            check(recursive["graph_callee_save_stores"] > 0, "recursive callee save not exercised")
            a, _ = compile_case(compiler, cases[0], "mem2reg+gvn", None, root / "default")
            b, _ = compile_case(compiler, cases[0], "mem2reg+gvn", "lru", root / "explicit", extra_flags=("--regalloc", "graph", "--regalloc", "lru"))
            check(a.read_bytes() == b.read_bytes(), "default/last selector behavior differs from LRU")
            # The graph backend must work without requesting its diagnostic report.
            a, ma = compile_case(compiler, EXTRA[2], "mem2reg+gvn", "graph", root / "graph-no-dump")
            b = root / "cross_call_spill/mem2reg+gvn/graph/on/program.s"
            check(a.read_bytes() == b.read_bytes() and ma == pressure, "graph dump changed actual emission")
            check(not (a.parent / "ir/regalloc.json").exists(), "graph dump is not opt-in")
            expect_exit(run([compiler, "--regalloc", "invalid"], root), 2)
            expect_exit(run([compiler, "--regalloc"], root), 2)
            print("PASS IR equivalence, spill/Phi/callee-save coverage, default/CLI selection")
    print(f"Compiler configurations: {compile_ok}/{len(jobs)}; failed configurations: {failures}")
    expected_mars = sum(len(c['runs']) for c, *_ in jobs)
    print(f"MARS execution: {mars_ok}/{expected_mars}" if args.mars_jar else "MARS execution: SKIPPED")
    return int(bool(failures))


if __name__ == "__main__":
    raise SystemExit(main())
