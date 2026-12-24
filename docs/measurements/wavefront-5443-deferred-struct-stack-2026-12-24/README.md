# The stack of a chain of deferred struct bodies (buster#5443)

A deferred struct body that needs another one parses it inside itself, and the caps of 256 parentheses and braces start
again in each. Measured on `main` at `b240bac49`; the fix is timed as `3e5e229b5` over
`717997137`; `10a6270` after it changes comments and docs only, with the same binaries. The first version (`afabf60ea`) read
1.0016 and 0.9990 with `buster-wf-cc`, 0.9982 and 0.9990 with `buster-wf-opt -O2`, on `sqlite3` and `shell`.

- **Stack by construct** (`scripts/stack.py`, `combo.py`, `caps.py` DRIVER: they find the smallest `RLIMIT_STACK` that a compile
  gets by with; cloud container, `-march=native`, `-O3`):
  - 1,000 structs, each with `__typeof__(((struct S0*)0)->a) a;`: 9.4 MB; with `char a[sizeof(struct S0)];`: 6.2 MB.
  - 30 structs with a dimension nested 60 deep: 11.3 MB; 60 such: 22.6 MB.
  - One body at the caps, the worst of 18 kinds: 1.9 MB. Expressions at the caps, the worst of 19 kinds: 3.0 MB (250 nested
    statement expressions).
- **Crashes** (`main-b240bac49-crashes.txt`, `scripts/chk.py` in a directory of those units, 8 MB of stack): 22 of 191 units
  end with SIGSEGV on `main`, none with the fix.
- **The recursive component** (`scripts/scc.py` on `call-graph/wavefront/wf_cc.ll`): 319 functions, 796 edges, before and after.
- **Time** on the 9700X (`wf_bench --sweep`): [`buster-wf-cc`](cc/table.md), [`buster-wf-opt -O2`](opt/table.md). Raw rows are in
  `cc/raw` and `opt/raw`.
