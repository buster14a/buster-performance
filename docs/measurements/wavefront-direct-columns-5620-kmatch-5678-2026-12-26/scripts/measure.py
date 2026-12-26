"""Fresh processes, matched placements. A balanced Latin square and its reverse."""
import csv
import os
import subprocess
import sys
from pathlib import Path

test, *args = sys.argv[1:]
assert os.sched_getaffinity(0) == {2}
assert Path("/sys/devices/system/cpu/cpu2/cpufreq/scaling_governor").read_text().strip() == "performance"
assert int(Path("/sys/devices/system/cpu/cpu10/online").read_text()) == 0
assert test in ("columns", "match")
if test == "columns":
    arms = ["stock", "post", "early", "stock_early", "direct", "restore"]
    pattern = [0, 1, 5, 2, 4, 3]
    rounds = 24
else:
    arms = ["ready", "opcode", "key", "scalar", "compress", "hist"]
    pattern = [0, 1, 5, 2, 4, 3]
    rounds = 24

with open("out/" + test + ".csv", "w") as out:
    table = csv.writer(out, lineterminator="\n")
    table.writerow(["round", "pad", "position", "arm", "region", "cycles:u", "instructions:u",
                    "branch-misses:u", "cycles:k", "enabled_ns", "running_ns"])
    for rep in range(rounds):
        for j in range(3):
            pad = (j + rep) % 3 * 512
            for pos, k in enumerate(pattern if (rep // len(arms)) % 2 == 0 else pattern[::-1]):
                i = (k + rep) % len(arms)
                cmd = ["bin/" + test + str(pad), *args]
                p = subprocess.run(cmd, env=dict(os.environ, ARM=str(i), MEASURE="1"),
                                   capture_output=True, text=True)
                if p.returncode:
                    raise RuntimeError((cmd, i, p.returncode, p.stdout, p.stderr))
                data = [s.split(",")[1:] for s in p.stdout.splitlines() if s.startswith("PMU,")]
                if test == "columns":
                    assert "verify_ok=1" in p.stdout
                    assert f"columns ok arm={i} funcs=2544 rows=282115 padded=376000" in p.stdout
                    assert [d[0] for d in data] == ["producer", "total"]
                else:
                    assert "order ok" in p.stdout
                    assert [d[0] for d in data] == ["first", "repeat32"]
                for d in data:
                    assert len(d) == 7 and int(d[-1]) > 0 and d[-1] == d[-2]
                    table.writerow([rep, pad, pos, arms[i], *d])
        out.flush()
