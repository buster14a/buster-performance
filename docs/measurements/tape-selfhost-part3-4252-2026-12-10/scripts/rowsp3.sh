#!/bin/bash
# rowsp3.sh COMPILER OUT [SAN]: CI's five tape sections of build/p3-wt's tools/ci/correctness.tests (cut from it at each run)
# with BUSTER_COMPILER=COMPILER, run from build/p3-wt by COMPILER's own `parallel` (the runner sets BUSTER_COMPILER to itself); a sanitizer's
# reports go to OUT.reports/.
set -u
L=/home/user/buster/build/selfhost-4252
cd /home/user/buster/build/p3-wt || exit 1
rm -rf "${2:?}.reports"; mkdir -p "$2.reports"
export MSAN_OPTIONS="log_path=$2.reports/r" ASAN_OPTIONS="log_path=$2.reports/r" UBSAN_OPTIONS="log_path=$2.reports/r" TSAN_OPTIONS="log_path=$2.reports/r"
# The five sections, cut from the tree's own inventory at each run (a list saved earlier misses main's later rows).
python3 - "$2.list" <<'PY'
import re, sys
titles = ["Test the tape path [1 CPU]", "Compare the tape path's typed streams with the lowering's [1 CPU]",
          "Hold the tape path's generator to the pipe's identifiers [1 CPU]",
          "Compare the tape path with the full pipeline on tests/'s and c-testsuite's C files [4 CPUs]",
          "Hold the tape path's -S text to its -c object [4 CPUs]"]
sections = re.split(r'(?m)^(?===)', open('tools/ci/correctness.tests').read())
keep = [s for s in sections if s.startswith('== ') and s.split('\n', 1)[0][3:].strip() in titles]
assert len(keep) == 5, len(keep)
open(sys.argv[1], 'w').write(''.join(keep))
PY
BUSTER_CORPUS=/home/user/buster/build/corpus BUSTER_COMPILER="$1" "$1" parallel --jobs "${JOBS:-3}" --timeout 3600 "$2.list" > "$2" 2>&1
echo "rows exit $? reports $(ls "$2.reports" | wc -l)"
