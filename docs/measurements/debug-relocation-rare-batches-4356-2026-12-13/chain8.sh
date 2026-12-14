#!/bin/bash
# chain8.sh: the change's parts alone on main, with the gate (GATE_CELL form): A the types by a table of bits, B the
# references into further sections of strings, C R_X86_64_NONE's lanes; then the gate, 7 rounds, against main6 and
# vec6 (chain6.sh's builds, the latter the third form, change3b.patch).
cd ~/buster-fast-bench/4356-claude || exit 1
./mk.sh bisA bisect-A.patch
./mk.sh bisB bisect-B.patch
./mk.sh bisC bisect-C.patch
./gate.sh g8 7 main6 vec6 bisA bisB bisC
echo done > chain8.status
