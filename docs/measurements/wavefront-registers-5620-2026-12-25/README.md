# Register allocation in `buster-wf-opt`: what better rules would save, and loop depth without dominators (buster#5620)

2026-12-25. Timings are from the Ryzen 7 9700X, under its lock.

**Step 1, finding loops without dominators, makes `sqlite3.c -O2` compile in 1.7% fewer cycles: 212.4 M to 208.8 M, user and kernel together.** The objects stay the same.

Step 0, the count of what steps 2 to 5 would save, follows in a later commit.

## Step 1: loop depth in one sweep

- **Cycles of the final code,** `2c9addc06` over `main` at `3b28b8d3`: [step1/cycles-final.md](step1/cycles-final.md), from [step1/cycles-final.txt](step1/cycles-final.txt). `scripts/stat.sh` runs `perf stat` on `sqlite3.c -O2` in the order main, head, head, main, 10 rounds at each of eight placements. `scripts/step1-cycles.py` prints the table.
- **The first commit over its base,** `5fc270f3a` over `bf4e2bed8`, read -2.3% in the same way ([step1/cycles.md](step1/cycles.md), from [step1/cycles.txt](step1/cycles.txt)). The instructions saved are the same, 4.5 M, so the rest is code placement. The commits in between merge `main`, change a comment and clear one more table before the sweep.
- **The sweep over six corpora,** for that first pair: [step1/table.md](step1/table.md), from `wf_bench --sweep`. The means go from 0.979 (`sqlite3`) to 0.996 (`lua33`), and the slowest placement reads 1.0018. The binaries' hashes are in `step1/manifest`, the raw samples in `ARCHIVED.tsv`.
- **`wf_gates`** on the branch's last commit `2c9addc06`: [step1/gates.txt](step1/gates.txt).
- **Same objects:** `scripts/same-objects.py` compares 1,622 units from both drivers at `-O1`, `-O2`, `-O3`, `-Os` and `-Oz`. None differs.
- **Every graph of five blocks:** `scripts/step1-all5.c` runs the self-test's comparison on all 28,629,151 of them. The self-test itself has all graphs of up to four blocks and 60,000 random ones.
- **Planted faults:** `scripts/mutants.py` changes the sweep in nine ways. The self-test catches eight. The ninth, leaving out B1's flag, changes nothing, since the sweep then refuses those functions itself.
