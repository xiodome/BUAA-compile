#!/usr/bin/env python3
"""Regression checks for paired benchmark accounting and validation."""
import sys
from pathlib import Path
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "benchmarks"))
from run_regalloc_benchmarks import (IR_FIELDS, MEASURE_FIELDS, STRATEGIES, delta, summarize,
                                     IR_KEYS, COUNTERS, GRAPH_KEYS, validate_metrics)


class PairedSummaryTests(unittest.TestCase):
    def setUp(self):
        self.cases = [{"name": "a", "group": "phase2", "runs": [{}, {}]},
                      {"name": "b", "group": "regalloc_stress", "runs": [{}]}]
        self.compiles = []
        self.executions = []
        for mode in ("none", "mem2reg"):
            for case in self.cases:
                for s in STRATEGIES:
                    row = {"workload": case["name"], "passes": mode, "regalloc": s,
                           "status": "passed", **dict.fromkeys((*IR_FIELDS, *MEASURE_FIELDS), 10), "compile_ms_median": 1.0}
                    row["mips_instructions"] = 6 if s == "graph" else 10
                    self.compiles.append(row)
                    for i in range(len(case["runs"])):
                        self.executions.append({"workload": case["name"], "passes": mode, "regalloc": s,
                                                "input_id": i+1, "status": "passed", "dynamic_instructions": 6 if s == "graph" else 10})

    def test_matched_totals_and_sign(self):
        result = summarize(self.compiles, self.executions, self.cases, False, ("none", "mem2reg"))
        self.assertEqual(result["compile_total"], 8)
        self.assertEqual(result["execution_total"], 12)
        for group in result["by_pass"].values():
            self.assertEqual(group["comparison"]["mips_instructions"], delta(20, 12))
            self.assertEqual(group["comparison"]["dynamic_instructions"], delta(30, 18))
            self.assertEqual(group["graph_wins"]["dynamic_instructions"], {"lower": 2, "equal": 0, "higher": 0})
        self.assertEqual(delta(10, 15)["reduction_percent"], -50)
        self.assertIsNone(delta(0, 2)["reduction_percent"])

    def test_one_failed_input_excludes_entire_workload_only_in_its_pass(self):
        next(r for r in self.executions if r["workload"] == "a" and r["passes"] == "none" and
             r["regalloc"] == "graph" and r["input_id"] == 2)["status"] = "failed"
        result = summarize(self.compiles, self.executions, self.cases, False, ("none", "mem2reg"))
        none, mem = result["by_pass"]["none"], result["by_pass"]["mem2reg"]
        self.assertEqual(result["execution_passed"], 11)
        self.assertEqual(none["matched_workloads"], ["b"])
        self.assertEqual(none["matched_inputs"], [["b", 1]])
        self.assertEqual(none["comparison"]["dynamic_instructions"], delta(10, 6))
        self.assertEqual(mem["matched_workloads"], ["a", "b"])

    def test_missing_result_does_not_shrink_denominator(self):
        result = summarize(self.compiles[:-1], self.executions[:-1], self.cases, False, ("none", "mem2reg"))
        self.assertEqual((result["compile_passed"], result["compile_total"]), (7, 8))
        self.assertEqual((result["execution_passed"], result["execution_total"]), (11, 12))

    def test_compile_only_not_runtime_success(self):
        result = summarize(self.compiles, [], self.cases, True, ("none", "mem2reg"))
        self.assertTrue(result["execution_skipped"])
        self.assertEqual(result["execution_total"], 0)
        self.assertIsNone(result["by_pass"]["none"]["comparison"]["dynamic_instructions"]["lru"])

    def test_duplicate_keys_rejected(self):
        with self.assertRaises(ValueError):
            summarize(self.compiles + [self.compiles[0]], self.executions, self.cases, False, ("none", "mem2reg"))

    def test_wrong_allocator_or_pass_rejected(self):
        metrics = {"schema_version": 1, "passes": "none", "regalloc": "lru", "backend_cleanup": True,
                   "ir_before": dict.fromkeys(IR_KEYS, 1), "ir_after": dict.fromkeys(IR_KEYS, 1),
                   **dict.fromkeys((*COUNTERS, *GRAPH_KEYS), 0)}
        validate_metrics(metrics, "none", "lru", True)
        with self.assertRaises(ValueError):
            validate_metrics(metrics, "none", "graph", True)
        with self.assertRaises(ValueError):
            validate_metrics(metrics, "mem2reg", "lru", True)
        metrics["graph_colored_values"] = 1
        with self.assertRaises(ValueError):
            validate_metrics(metrics, "none", "lru", True)


if __name__ == "__main__":
    unittest.main()
