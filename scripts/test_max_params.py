#!/usr/bin/env python3
"""Tests for the --max-params / --max_params command-line option.

Run with: CSMITH=build/csmith python3 scripts/test_max_params.py -v
"""

import os
import re
import subprocess
import unittest

CSMITH = os.environ.get("CSMITH", "build/csmith")
FUNC_LINE = re.compile(r"^[^\s(][^(]*\bfunc_\d+\(([^()]*)\)\s*;?\s*$")
SEEDS = range(1, 11)


def param_counts(args, seed):
    """Run csmith and return the parameter count of each function line."""
    proc = subprocess.run(
        [CSMITH, *args, "--seed", str(seed)],
        capture_output=True,
        text=True,
        timeout=600,
        check=False,
    )
    if proc.returncode != 0:
        raise AssertionError(
            f"csmith {' '.join(args)} --seed {seed} exited {proc.returncode}: "
            f"{proc.stderr.strip()}"
        )
    counts = []
    for line in proc.stdout.splitlines():
        m = FUNC_LINE.match(line)
        if not m:
            continue
        text = m.group(1).strip()
        counts.append(0 if text in ("", "void") else text.count(",") + 1)
    return counts


class MaxParamsTest(unittest.TestCase):
    def test_max_params_limits_parameters(self):
        for seed in SEEDS:
            for count in param_counts(["--max_params", "2"], seed):
                self.assertLessEqual(count, 2, f"seed {seed}")

    def test_max_params_hyphen_spelling_limits_parameters(self):
        for seed in SEEDS:
            for count in param_counts(["--max-params", "1"], seed):
                self.assertLessEqual(count, 1, f"seed {seed}")

    def test_default_allows_more_than_two(self):
        most = max(
            (max(param_counts([], seed), default=0) for seed in SEEDS), default=0
        )
        self.assertGreater(most, 2)

    def test_zero_rejected(self):
        proc = subprocess.run(
            [CSMITH, "--max-params", "0", "--seed", "1"],
            capture_output=True,
            text=True,
            timeout=600,
            check=False,
        )
        self.assertNotEqual(proc.returncode, 0)
        self.assertIn("max-params must be at least 1", proc.stdout + proc.stderr)


if __name__ == "__main__":
    unittest.main()
