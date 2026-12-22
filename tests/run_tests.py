#!/usr/bin/env python3
"""Hermetic compiler regression tests; optionally run generated MIPS in MARS."""
import argparse
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import tempfile
from mars_runner import prepare_mars


ROOT = Path(__file__).resolve().parent.parent
TIMEOUT = 15


def run(args, cwd, stdin=""):
    return subprocess.run(
        [str(arg) for arg in args], cwd=cwd, input=stdin, text=True,
        encoding="utf-8", errors="replace", capture_output=True, timeout=TIMEOUT,
    )


def check(condition, message):
    if not condition:
        raise AssertionError(message)


def expect_exit(process, code):
    check(process.returncode == code,
          f"expected exit {code}, got {process.returncode}\n"
          f"stdout: {process.stdout}\nstderr: {process.stderr}")


def compile_case(compiler, case, level, directory):
    directory.mkdir(parents=True)
    source = directory / "input program.sy"
    source.write_bytes(case["source"].encode("utf-8"))
    assembly = directory / "artifacts" / "result.s"
    diagnostics = directory / "artifacts" / "errors.txt"
    dumps = directory / "artifacts" / "ir dumps"
    result = run([compiler, source, level, "-o", assembly, "--dump-dir", dumps,
                  "--error-file", diagnostics], directory)
    return result, assembly, diagnostics, dumps


def verify_valid(compiler, case, level, directory):
    result, assembly, diagnostics, dumps = compile_case(compiler, case, level, directory)
    expect_exit(result, 0)
    expected_level = 0 if level == "-O0" else 1
    check(f"Mid-end finished! LEVEL:{expected_level}" in result.stdout,
          f"optimization level ignored: {result.stdout}")
    check(diagnostics.is_file() and not diagnostics.read_bytes(), "nonempty diagnostics")
    metrics = json.loads((dumps / "metrics.json").read_text())
    check(metrics["passes"] == ("none" if level == "-O0" else "mem2reg+gvn"), "wrong metrics pass configuration")
    check(metrics["backend_cleanup"] is True, "legacy cleanup default changed")
    text = assembly.read_text(encoding="utf-8", errors="replace")
    check(".data" in text and ".text" in text and "main:" in text, "invalid MIPS structure")
    for name in ("lexer.txt", "parser.txt", "symbol.txt", "llvm_ir.txt", "mid_end.txt"):
        check((dumps / name).stat().st_size > 0, f"missing/empty artifact: {name}")
    for name in ("CFG.txt", "mem2reg.txt"):
        check((dumps / name).is_file() == (level == "-O1"), f"unexpected artifact: {name}")
    return assembly, dumps


def verify_invalid(compiler, case, directory):
    result, assembly, diagnostics, _ = compile_case(compiler, case, "-O1", directory)
    expect_exit(result, 1)
    check(not assembly.exists(), "invalid source generated assembly")
    if "errors" in case:
        actual = diagnostics.read_text().splitlines()
        check(actual == case["errors"], f"expected {case['errors']}, got {actual}")
    else:
        check(case["stderr"] in result.stderr, f"diagnostic missing: {result.stderr}")


def verify_mars(prefix, assembly, sample):
    result = run([*prefix, "nc", "me", "sm", "ae1", "se1", assembly],
                 assembly.parent, sample["input"])
    expect_exit(result, 0)
    check(result.stdout == sample["output"],
          f"expected {sample['output']!r}, got {result.stdout!r}\n{result.stderr}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", type=Path, required=True)
    parser.add_argument("--mars-jar", type=Path)
    parser.add_argument("--java", default=os.getenv("MARS_JAVA", "java"),
                        help="Java executable for MARS (or MARS_JAVA environment variable)")
    parser.add_argument("--javac", default=os.getenv("MARS_JAVAC"))
    parser.add_argument("--require-mars", action="store_true")
    parser.add_argument("--compile-only", action="store_true")
    args = parser.parse_args()
    compiler = args.compiler.resolve()
    if not compiler.is_file():
        parser.error(f"compiler not found: {compiler}")
    if args.compile_only and args.require_mars:
        parser.error("--compile-only and --require-mars are mutually exclusive")
    jar = args.mars_jar or (Path(os.environ["MARS_JAR"]) if os.getenv("MARS_JAR") else None)
    if args.compile_only:
        jar = None
    java = None
    if jar:
        jar = jar.resolve()
        java = shutil.which(args.java)
        if not jar.is_file() or not java:
            parser.error(f"MARS requires Java and an existing jar: {jar}")
    if args.require_mars and not jar:
        parser.error("specify --mars-jar or set MARS_JAR")
    cases = json.loads((ROOT / "tests" / "cases.json").read_text(encoding="utf-8"))
    counts = {"passed": 0, "failed": 0, "mars_passed": 0, "mars_failed": 0}

    def report(name, action, mars=False):
        prefix = "mars_" if mars else ""
        try:
            value = action()
            counts[prefix + "passed"] += 1
            print(f"PASS {name}")
            return value
        except (AssertionError, OSError, subprocess.TimeoutExpired) as exc:
            counts[prefix + "failed"] += 1
            print(f"FAIL {name}: {exc}")
            return None

    with tempfile.TemporaryDirectory(prefix="sysy regression ") as temp:
        temp = Path(temp)
        try:
            mars_prefix = prepare_mars(java, jar, temp / "mars-helper", args.javac) if jar else None
        except (ValueError, OSError, subprocess.TimeoutExpired) as exc:
            parser.error(str(exc))
        valid_artifacts = {}
        for case in cases["valid"]:
            for level in ("-O0", "-O1"):
                label = case["name"] + "_" + level[1:]
                artifacts = report(label, lambda: verify_valid(compiler, case, level, temp / label))
                if artifacts:
                    valid_artifacts[label] = artifacts
                    if jar:
                        for i, sample in enumerate(case["runs"]):
                            report(f"{label}/mars/{i}", lambda: verify_mars(mars_prefix, artifacts[0], sample), True)
        for case in cases["invalid"]:
            report(case["name"], lambda: verify_invalid(compiler, case, temp / case["name"]))

        def verify_optimization():
            baseline = valid_artifacts.get("repeated_expression_O0")
            optimized = valid_artifacts.get("repeated_expression_O1")
            check(baseline and optimized, "required optimization fixtures failed")
            b = (baseline[1] / "mid_end.txt").read_text()
            o = (optimized[1] / "mem2reg.txt").read_text()
            count = lambda text: len(re.findall(r"=\s*(?:load|mul)\b|^\s*store\b", text, re.M))
            check(count(o) < count(b), "optimized IR did not reduce load/store/mul count")
        report("optimization_switch_and_reduction", verify_optimization)

        def verify_legacy():
            cwd = temp / "legacy"
            cwd.mkdir()
            (cwd / "testfile.txt").write_text(cases["valid"][0]["source"])
            (cwd / "error.txt").write_text("stale diagnostic\n")
            expect_exit(run([compiler], cwd), 0)
            check((cwd / "mips.txt").is_file(), "missing legacy mips.txt")
            check((cwd / "Output" / "llvm_ir.txt").is_file(), "missing legacy Output directory")
            check(not (cwd / "error.txt").read_bytes(), "stale diagnostics were not cleared")
        report("legacy_mode", verify_legacy)

        def verify_cli():
            cwd = temp / "cli"
            cwd.mkdir()
            help_result = run([compiler, "--help"], cwd)
            expect_exit(help_result, 0)
            check("-O0|-O1" in help_result.stdout, "help does not describe optimization flags")
            expect_exit(run([compiler, "--unknown"], cwd), 2)
            expect_exit(run([compiler, "-o"], cwd), 2)
            expect_exit(run([compiler, "--passes", "gvn"], cwd), 2)
            expect_exit(run([compiler, "--backend-cleanup", "maybe"], cwd), 2)
            expect_exit(run([compiler, "missing.sy"], cwd), 3)
            source = cwd / "source.sy"
            original = cases["valid"][0]["source"]
            source.write_text(original)
            expect_exit(run([compiler, source, "-o", source], cwd), 2)
            check(source.read_text() == original, "input was overwritten")
            expect_exit(run([compiler, source, "-o", "duplicate.txt", "--error-file", "duplicate.txt"], cwd), 2)
            (cwd / "blocked").write_text("not a directory")
            expect_exit(run([compiler, source, "--dump-dir", "blocked"], cwd), 3)
        report("cli_and_path_errors", verify_cli)

    print(f"\nCompiler checks: {counts['passed']} passed, {counts['failed']} failed")
    if jar:
        print(f"MARS execution: {counts['mars_passed']} passed, {counts['mars_failed']} failed")
    else:
        print("MARS execution: SKIPPED (no simulator requested/configured)")
    return int(bool(counts["failed"] or counts["mars_failed"]))


if __name__ == "__main__":
    raise SystemExit(main())
