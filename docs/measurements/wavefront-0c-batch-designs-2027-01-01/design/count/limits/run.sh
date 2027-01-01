#!/bin/bash
# run.sh BUSTER_TREE INSTRUCTIONS.XML BUSTER_CC ARGS...: what the chain needs at least on Zen 4 and on Zen 5, and the same for today's vector functions.
# INSTRUCTIONS.XML is https://uops.info/instructions.xml. BUSTER_CC ARGS... compiles sqlite3.c with today's compiler, built with symbols. The recordings are record.sh's.
set -e
here=$(cd "$(dirname "$0")" && pwd); tree=$1; xml=$2; shift 2
out=$(mktemp -d); cd "$out"
# The step counter stops by itself after 40 seconds.
EXTRA="-DSTEP -static -no-pie" "$here/../build.sh" "$tree"; mv "$here/../pipe4" .; rm -f "$here/../decl"
clang -std=gnu23 -O2 -o step "$here/step.c"; python3 -I "$here/forms.py" "$xml" forms.json
objdump -d -M intel --no-show-raw-insn pipe4 > pipe4.s
grep -P -A1 '\tint3' pipe4.s | awk -F: '/int3/ { a = $1; next } a != "" && NF > 1 { gsub(/ /, "", a); print a, ($0 ~ /DWORD/ ? 2 : $0 ~ /data16/ ? 3 : 1); a = "" }' > stops
STOPS=stops OUT=sqlite3.hist EVERY=8 ./step ./pipe4 sqlite3 6144 first > /dev/null & STOPS=stops OUT=raddbg.hist EVERY=32 ./step ./pipe4 raddbg 6144 first > /dev/null; wait
echo "## sqlite3.c, every 8th chunk"; python3 "$here/mix.py" pipe4.s sqlite3.hist forms.json 40.4 | tee mix.out; echo "## raddbg_main.c, every 32nd chunk"; python3 "$here/mix.py" pipe4.s raddbg.hist forms.json 40.5
printf '#!/bin/bash\nfor i in $(seq 40); do "$@" > /dev/null 2>&1; done\n' > forty.sh
perf record -q -e ibs_op/cnt_ctl=1,swfilt=1/u -c 20000 -o ibs.data bash forty.sh "$@" > /dev/null 2>&1
perf script -i ibs.data -F ip,sym,symoff 2> /dev/null | awk '{ print $2 }' | sort | uniq -c > samples
objdump -d -M intel --no-show-raw-insn "$1" > cc.s
echo "## today's vector functions, cycles and limits an instruction"; python3 "$here/calib.py" $(grep -o 'together [0-9.]*' mix.out | cut -d' ' -f2) 19.74 cc.s samples forms.json "$here/mix.py"
rm -r "$out"
