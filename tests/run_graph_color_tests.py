#!/usr/bin/env python3
"""Independently reconstruct graphs and replay/verify the coloring plans."""
import argparse
from itertools import combinations, product
import json
from pathlib import Path
import subprocess
import tempfile
from run_liveness_tests import ROOT, check, verify_function


PALETTE = set(range(8, 24))
SAVED = set(range(16, 24))
MODES = ("none", "mem2reg", "mem2reg+gvn")


def load_cases():
    cases = json.loads((ROOT / "tests/cases.json").read_text(encoding="utf-8"))["valid"]
    extra = json.loads((ROOT / "benchmarks/workloads.json").read_text(encoding="utf-8"))
    for case in extra:
        if "source_file" in case:
            case["source"] = (ROOT / "benchmarks" / case["source_file"]).read_text(encoding="utf-8")
    return cases + extra


def expected_graph(live):
    # Use ordinary Python sets and pair combinations, not the C matrix.
    stack = set(live["stack_slots"])
    ids, edges, across = set(), set(), set()
    for block in live["blocks"]:
        for ins in block["instructions"]:
            ids.update(ins["use"]); ids.update(ins["def"])
            for key in ("in", "out", "def"):
                edges.update(combinations(sorted(set(ins[key]) - stack), 2))
            definitions = set(ins["def"]) - stack
            for k in ("out", "use"):
                edges.update(tuple(sorted((a, b))) for a, b in
                             product(definitions, set(ins[k]) - stack) if a != b)
            if ins["opcode"] == "call":
                across.update((set(ins["in"]) & set(ins["out"])) - definitions - stack)
        for edge in block["edges"]:
            ids.update(edge["use"])
            edges.update(combinations(sorted(set(edge["live"]) - stack), 2))
    return ids - stack, edges, across


def verify_graph(func, live):
    verify_function(live)
    ids, edges, across = expected_graph(live)
    nodes = {node["id"]: node for node in func["nodes"]}
    check(func["name"] == live["name"] and func["verified"] is True, "function/mapping mismatch")
    check([node["id"] for node in func["nodes"]] == sorted(ids), "incorrect graph candidates or duplicates")
    check(func["vertex_count"] == len(ids) and func["edge_count"] == len(edges), "wrong graph counts")
    check([tuple(e) for e in func["edges"]] == sorted(edges), "incorrect, duplicate or unordered graph edges")
    neighbors = {v: set() for v in ids}
    for a, b in edges:
        neighbors[a].add(b); neighbors[b].add(a)
    allowed = {}
    for v, node in nodes.items():
        check(node["degree"] == len(neighbors[v]), "degree mismatch")
        check(node["live_across_call"] == (v in across), "incorrect cross-call classification")
        allowed[v] = SAVED if v in across else PALETTE
        check(node["allowed_registers"] == sorted(allowed[v]), "incorrect register palette")

    # Replay Simplify, independently computing the current degree via set intersection.
    remaining = set(ids)
    potential = set()
    order = func["simplify_order"]
    check(len(order) == len(ids) and set(order) == ids, "simplify order is not a permutation")
    for v in order:
        low = [u for u in remaining if len(neighbors[u] & remaining) < len(allowed[u])]
        if low:
            expected = min(low)
        else:
            expected = min(remaining, key=lambda u: (-len(neighbors[u] & remaining), u))
            potential.add(v)
        check(v == expected, "non-deterministic or invalid simplify choice")
        remaining.remove(v)
    check(potential == {v for v in ids if nodes[v]["potential_spill"]}, "incorrect optimistic spill marks")
    check(func["potential_spill_count"] == len(potential), "potential spill count mismatch")

    assigned = {}
    spilled = set()
    for v in reversed(order):
        feasible = allowed[v] - {assigned[u] for u in neighbors[v] if u in assigned}
        node = nodes[v]
        if feasible:
            c = min(feasible)
            check(node["physical_register"] == c and node["status"] == "colored", "invalid select color")
            name = f"$t{c-8}" if c < 16 else f"$s{c-16}"
            check(node["register_name"] == name, "register label mismatch")
            assigned[v] = c
        else:
            check(node["physical_register"] is None and node["register_name"] is None and
                  node["status"] == "spill" and v in potential, "invalid final spill")
            spilled.add(v)
    check(func["spill_count"] == len(spilled), "actual spill count mismatch")
    check(all(a not in assigned or b not in assigned or assigned[a] != assigned[b] for a, b in edges),
          "adjacent vertices share a physical register")
    return len(ids), len(edges), len(across), len(potential), len(spilled)


def compile_case(compiler, case, mode, root, flags):
    root.mkdir(parents=True)
    source = root / "program.sy"
    source.write_bytes(case["source"].encode("utf-8"))
    args = [str(compiler), str(source), "--passes", mode, "-o", str(root / "program.s"),
            "--error-file", str(root / "errors.txt"), "--dump-dir", str(root / "ir"), *flags]
    p = subprocess.run(args, cwd=root, capture_output=True, timeout=30)
    check(p.returncode == 0, f"{case['name']} {mode}: {p.stderr.decode(errors='replace')}")
    check(not (root / "errors.txt").read_bytes(), "unexpected source errors")


def load_report(root, filename):
    return json.loads((root / "ir" / filename).read_text(encoding="utf-8"))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--compiler", type=Path, required=True)
    args = parser.parse_args()
    compiler = args.compiler.resolve()
    cases = load_cases()
    totals = {m: [0] * 5 for m in MODES}
    count = 0
    pressure_spilled = False
    with tempfile.TemporaryDirectory(prefix="compiler-graph-") as tmp:
        for case in cases:
            for mode in MODES:
                root = Path(tmp) / case["name"] / mode.replace("+", "_")
                plain, analysis = root / "plain", root / "analysis"
                compile_case(compiler, case, mode, plain, [])
                compile_case(compiler, case, mode, analysis, ["--dump-liveness", "--dump-regalloc"])
                check(not (plain / "ir/regalloc.json").exists(), "graph analysis must be opt-in")
                for file in ("program.s", "ir/metrics.json"):
                    check((plain / file).read_bytes() == (analysis / file).read_bytes(),
                          f"{case['name']} {mode}: graph analysis changed {file}")
                live = load_report(analysis, "liveness.json")
                plan = load_report(analysis, "regalloc.json")
                check(plan["schema_version"] == 1 and plan["mode"] == "analysis-only", "wrong report mode")
                check(plan["algorithm"] == "optimistic-simplify-select", "wrong algorithm")
                check(plan["palette"] == sorted(PALETTE) and plan["cross_call_palette"] == sorted(SAVED),
                      "wrong palette")
                check(len(live["functions"]) == len(plan["functions"]) > 0, "missing function")
                for f, l in zip(plan["functions"], live["functions"]):
                    sizes = verify_graph(f, l)
                    totals[mode] = [a + b for a, b in zip(totals[mode], sizes)]
                    if case["name"] == "register_pressure" and mode == "mem2reg+gvn" and sizes[-1]:
                        pressure_spilled = True
                if case["name"] == "register_pressure" and mode == "mem2reg+gvn":
                    standalone = root / "standalone"
                    compile_case(compiler, case, mode, standalone, ["--dump-regalloc"])
                    check(not (standalone / "ir/liveness.json").exists(), "graph dump must be independently usable")
                    check((standalone / "ir/regalloc.json").read_bytes() ==
                          (analysis / "ir/regalloc.json").read_bytes(), "non-deterministic graph report")
                    for file in ("program.s", "ir/metrics.json"):
                        check((plain / file).read_bytes() == (standalone / file).read_bytes(),
                              "standalone graph report changed compiler outputs")
                print(f"PASS {case['name']} {mode}", flush=True)
                count += 1
    check(pressure_spilled, "optimized pressure workload did not exercise a final spill")
    check(sum(v[2] for v in totals.values()) > 0, "cross-call constraints were not exercised")
    print("mode: vertices edges cross_call potential_spills final_spills")
    for mode, sizes in totals.items():
        print(f"{mode}: {' '.join(map(str, sizes))}")
    print(f"Graph integration: {count}/{len(cases)*len(MODES)} passed; zero coloring conflicts; outputs byte-identical")


if __name__ == "__main__":
    main()
