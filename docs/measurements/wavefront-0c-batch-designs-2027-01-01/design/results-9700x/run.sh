#!/bin/bash
cd /dev/shm/rounds-4961-claude
for r in $(seq 11); do for p in sqlite3 raddbg lnk; do taskset -c 2 ./pipe4 $p 6144 first > first.$p.$r 2>&1; taskset -c 2 ./decl $p 6144 > decl.$p.$r 2>&1; done; done
for p in sqlite3 raddbg lnk; do taskset -c 2 ./pipe4 $p 6144 > warm.$p 2>&1; done
