#!/usr/bin/env python3
"""Compile and run csmith's output, as a check on the generated programs.

Each program is built at -O0, at -O2, and with ASan and UBSan.  All builds must
compile, run without a sanitizer report, and print the same checksum.  Programs
that run for too long are skipped, since csmith does not guarantee termination.
"""

import argparse
import os
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

from compare_csmith_outputs import resolve_executable

CONFIGS = {
    "O0": ["-O0"],
    "O2": ["-O2"],
    # csmith takes the addresses of packed struct fields, so its programs make
    # misaligned accesses; don't report those.
    "sanitized": [
        "-O1",
        "-fsanitize=address,undefined",
        "-fno-sanitize=alignment",
        "-fno-sanitize-recover=all",
    ],
}


def check_seed(seed, args, tmp):
    """Return (status, detail), where status is "ok", "timeout", or "FAIL"."""
    src = os.path.join(tmp, f"{seed}.c")
    with open(src, "w") as f:
        gen = subprocess.run([args.csmith, "--seed", str(seed)], stdout=f)
    if gen.returncode != 0:
        return "FAIL", f"csmith exited with {gen.returncode}"

    outputs = {}
    for name, flags in CONFIGS.items():
        exe = os.path.join(tmp, f"{seed}.{name}")
        cmd = [args.cc, "-w", *flags, "-I", args.include, src, "-o", exe]
        cc = subprocess.run(cmd, capture_output=True, text=True, errors="replace")
        if cc.returncode != 0:
            return "FAIL", f"{name}: compilation failed\n{cc.stderr[:4000]}"
        try:
            res = subprocess.run(
                [exe],
                capture_output=True,
                text=True,
                errors="replace",
                timeout=args.timeout,
            )
        except subprocess.TimeoutExpired:
            return "timeout", name
        finally:
            os.remove(exe)
        if res.returncode != 0:
            return "FAIL", f"{name}: exit code {res.returncode}\n{res.stderr[:4000]}"
        outputs[name] = res.stdout
    if len(set(outputs.values())) != 1:
        return "FAIL", f"checksums differ: {outputs}"
    return "ok", ""


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("csmith", help="path to the csmith executable")
    parser.add_argument("include", help="directory holding the installed csmith.h")
    parser.add_argument("--cc", default=os.environ.get("CC", "cc"))
    parser.add_argument("-n", "--seeds", type=int, default=100)
    parser.add_argument("-j", "--jobs", type=int, default=os.cpu_count() or 1)
    parser.add_argument(
        "--timeout", type=float, default=5.0, help="seconds per program (default: 5)"
    )
    args = parser.parse_args()
    args.csmith = resolve_executable(args.csmith)

    counts = {"ok": 0, "timeout": 0, "FAIL": 0}
    with tempfile.TemporaryDirectory() as tmp:
        with ThreadPoolExecutor(args.jobs) as pool:
            results = pool.map(lambda s: check_seed(s, args, tmp), range(args.seeds))
            for seed, (status, detail) in enumerate(results):
                counts[status] += 1
                if status != "ok":
                    print(f"seed {seed}: {status}: {detail}", flush=True)

    print(", ".join(f"{n} {status}" for status, n in counts.items()))
    if counts["FAIL"] or not counts["ok"]:
        sys.exit(1)


if __name__ == "__main__":
    main()
