#!/usr/bin/env python3
"""Validate backend liveness against an independent set-based fixed point."""
import argparse
import json
from pathlib import Path
import subprocess
import tempfile


ROOT = Path(__file__).resolve().parents[1]


def check(condition, message):
    if not condition:
        raise AssertionError(message)


def values(obj, key):
    return set(obj[key])


def verify_function(func):
    blocks = func["blocks"]
    count = len(blocks)
    check(count > 0 and func["iterations"] >= 1, "empty function analysis")
    upper = func["register_limit"]
    stack_slots = set()
    for b, block in enumerate(blocks):
        check(block["index"] == b, "invalid block index")
        uses, defs = set(), set()
        for j, ins in enumerate(block["instructions"]):
            check(ins["index"] == j, "incorrect instruction index")
            for key in ("use", "def", "in", "out"):
                check(ins[key] == sorted(set(ins[key])) and all(0 <= v < upper for v in ins[key]),
                      "invalid register ID/set")
            uses |= values(ins, "use") - defs
            defs |= values(ins, "def")
            if ins["opcode"] == "alloca":
                stack_slots |= values(ins, "def")
            if ins["opcode"] in ("store", "label", "br", "ret"):
                check(not ins["def"], "non-defining opcode has a definition")
            if ins["opcode"] == "phi":
                check(len(ins["def"]) == 1 and not ins["use"], "Phi load must define only its result")
        check(uses == values(block, "use") and defs == values(block, "def"), "block GEN/KILL mismatch")
        check(block["instructions"][-1]["opcode"] in ("br", "ret"), "invalid terminator")
        if block["instructions"][-1]["opcode"] == "ret":
            check(not block["edges"], "return has successors")
        targets = [e["target"] for e in block["edges"]]
        check(len(targets) == len(set(targets)) <= 2 and all(0 <= t < count for t in targets), "invalid edge")
        for edge in block["edges"]:
            phis = set().union(*(values(i, "def") for i in blocks[edge["target"]]["instructions"]
                                 if i["opcode"] == "phi"))
            check(values(edge, "phi_destinations") <= phis, "Phi edge targets wrong successor")
    check(stack_slots == values(func, "stack_slots"), "alloca classification mismatch")

    # Jacobi-style simultaneous iteration, independent of the C reverse sweep.
    ins = [set() for _ in blocks]
    while True:
        outs = [set().union(*(ins[e["target"]] | values(e, "use") for e in b["edges"])) for b in blocks]
        updated = [values(b, "use") | (o - values(b, "def")) for b, o in zip(blocks, outs)]
        if updated == ins:
            break
        ins = updated
    reach = {0}
    while True:
        updated = reach | {e["target"] for k in reach for e in blocks[k]["edges"]}
        if updated == reach:
            break
        reach = updated
    for k, block in enumerate(blocks):
        check(values(block, "in") == ins[k] and values(block, "out") == outs[k],
              "block fixed point mismatch")
        check(block["reachable"] == (k in reach), "reachability mismatch")
        for edge in block["edges"]:
            check(values(edge, "live") == ins[edge["target"]] | values(edge, "use"), "edge live mismatch")
        alive = outs[k]
        for i in reversed(block["instructions"]):
            check(values(i, "out") == alive, "instruction OUT mismatch")
            alive = values(i, "use") | (alive - values(i, "def"))
            check(values(i, "in") == alive, "instruction IN mismatch")
        check(alive == ins[k], "instruction/block entry mismatch")


def compile_case(compiler, case, mode, root, enabled):
    direct = root / ("analysis" if enabled else "plain")
    direct.mkdir()
    source = direct / "program.sy"
    source.write_bytes(case["source"].encode("utf-8"))
    args = [str(compiler), str(source), "--passes", mode,
            "-o", str(direct / "program.s"), "--error-file", str(direct / "errors.txt"),
            "--dump-dir", str(direct / "ir")]
    if enabled:
        args.append("--dump-liveness")
    result = subprocess.run(args, cwd=direct, capture_output=True, timeout=30)
    check(result.returncode == 0, f"{case['name']} {mode}: {result.stderr.decode(errors='replace')}")
    check(not (direct / "errors.txt").read_bytes(), "unexpected source errors")
    return direct


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--compiler", required=True, type=Path)
    args = parser.parse_args()
    compiler = args.compiler.resolve()
    regression = json.loads((ROOT / "tests/cases.json").read_text(encoding="utf-8"))["valid"]
    benchmarks = json.loads((ROOT / "benchmarks/workloads.json").read_text(encoding="utf-8"))
    for case in benchmarks:
        if "source_file" in case:
            case["source"] = (ROOT / "benchmarks" / case["source_file"]).read_text(encoding="utf-8")
    cases = regression + benchmarks
    count = 0
    saw_phi = saw_backedge = saw_call_crossing = False
    with tempfile.TemporaryDirectory(prefix="compiler-liveness-") as working:
        for case in cases:
            for mode in ("none", "mem2reg", "mem2reg+gvn"):
                root = Path(working) / case["name"] / mode.replace("+", "_")
                root.mkdir(parents=True)
                plain = compile_case(compiler, case, mode, root, False)
                analyzed = compile_case(compiler, case, mode, root, True)
                check(not (plain / "ir/liveness.json").exists(), "analysis is not opt-in")
                for artifact in ("program.s", "ir/metrics.json"):
                    check((plain / artifact).read_bytes() == (analyzed / artifact).read_bytes(),
                          f"{case['name']} {mode}: analysis changed {artifact}")
                report = json.loads((analyzed / "ir/liveness.json").read_text(encoding="utf-8"))
                check(report["schema_version"] == 1 and report["functions"], "invalid report")
                for func in report["functions"]:
                    verify_function(func)
                    for b in func["blocks"]:
                        saw_phi |= any(e["phi_destinations"] for e in b["edges"])
                        saw_backedge |= any(e["target"] <= b["index"] for e in b["edges"])
                        saw_call_crossing |= any(i["opcode"] == "call" and bool(values(i, "in") & values(i, "out"))
                                                 for i in b["instructions"])
                if mode == "none":
                    check(not any(e["phi_destinations"] for f in report["functions"] for b in f["blocks"]
                                  for e in b["edges"]), "baseline has lowered Phi metadata")
                count += 1
                print(f"PASS {case['name']} {mode}", flush=True)
    check(saw_phi and saw_backedge and saw_call_crossing, "missing Phi/loop/call-crossing coverage")
    print(f"Liveness integration: {count}/{len(cases)*3} passed; assembly and metrics byte-identical")


if __name__ == "__main__":
    main()
