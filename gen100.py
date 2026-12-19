import subprocess
import sys

failed = []
for seed in range(100):
    print("Generating with seed", seed, flush=True)
    with open(str(seed) + ".c", "w") as out:
        result = subprocess.run(["./csmith", "-s", str(seed)], stdout=out)
    if result.returncode != 0:
        print("csmith failed with seed", seed, "- exit code", result.returncode)
        failed.append(seed)

if failed:
    sys.exit("csmith failed on " + str(len(failed)) + " seed(s): " + str(failed))
