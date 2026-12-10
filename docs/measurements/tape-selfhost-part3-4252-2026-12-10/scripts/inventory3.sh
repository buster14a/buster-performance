#!/bin/bash
# inventory3.sh COMPILER OUT: the whole of tools/ci/correctness.tests at build/p3-wt (2b971a0e8), run by COMPILER's own
# `parallel` (the runner sets BUSTER_COMPILER to itself), 4 jobs. Sections that need what this container lacks fail
# here; each failure is rerun on main's Develop build before it is called the branch's.
set -u
cd /home/user/buster/build/p3-wt || exit 1
BUSTER_CORPUS=/home/user/buster/build/corpus BUSTER_COMPILER="$1" "$1" parallel --jobs 4 --timeout 3600 tools/ci/correctness.tests > "$2" 2>&1
echo "inventory exit $?"
