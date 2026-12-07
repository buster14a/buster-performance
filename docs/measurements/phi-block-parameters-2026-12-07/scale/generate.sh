#!/usr/bin/env bash
# One function whose switch of N cases joins at one block: each case calls g and assigns two locals, so the join has
# N + 2 predecessors and two phis (the census of join-4000.c: P 4002, K 2).
set -euo pipefail
n=${1:?usage: generate.sh N}
echo "int g(int); int f(int x, int y) { int r = 0; int s = y; switch (x) {"
for ((i = 0; i < n; i++)); do echo "case $i: r = g(y + $i); s = r ^ $i; break;"; done
echo "} return r + s; }"
