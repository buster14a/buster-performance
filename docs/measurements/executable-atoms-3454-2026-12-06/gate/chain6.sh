#!/bin/bash
# chain6.sh: where the 4-lane count of the smallest links goes: 64 workers as a dynamic PIE, 2,000 as a shared library.
cd ~/buster-fast-bench/3454-atoms-claude-fable || exit 1
rm -f chain6.status
./prof4.sh p3 dynamic 64 main head5
./prof4.sh p4 shared 2000 main head5
echo done > chain6.status
