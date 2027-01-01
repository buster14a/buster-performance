#!/bin/bash
# kinds.sh CPU OUT: what each kind of operator takes (5 fresh processes), and each chunk right after itself (the second pass over it is timed)
cd "$(dirname "$0")"; mkdir -p $2
for i in 1 2 3 4 5; do for p in sqlite3 raddbg lnk; do KINDT=1 ENGINE=$PWD taskset -c $1 ./pipe4 $p 6144 first 2>/dev/null | grep -a "handover by" > $2/$p.k.$i; done; done
for p in sqlite3 raddbg lnk; do taskset -c $1 ./pipe4 $p 6144 2>/dev/null | grep -a "WITH THE" > $2/$p.warm.a; ENGINE=$PWD taskset -c $1 ./pipe4 $p 6144 2>/dev/null | grep -a "WITH THE" > $2/$p.warm.b; done
