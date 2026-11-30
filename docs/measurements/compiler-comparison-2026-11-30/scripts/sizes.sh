#!/bin/bash
# Executable-section bytes (every SHF_EXECINSTR section) of each config's objects per corpus, over the units every
# config compiled; and which path wrote buster's objects (.comment: "buster tape", "buster direct", else the pipeline).
. "$(dirname "$0")/common.sh"
cd $W/objects
for corpus in $CORPORA; do
    common=$(for c in $CONFIGS; do (cd $corpus/$c && ls *.o); done | sort | uniq -c | awk -v n=$(echo $CONFIGS | wc -w) '$1==n {print $2}')
    echo "### $corpus: $(echo $common | wc -w) common objects"
    for c in $CONFIGS; do
        bytes=0; tape=0; direct=0; other=0
        for o in $common; do
            b=$(readelf -SW $corpus/$c/$o | awk '/^ *\[ *[0-9]+\]/ { s=$0; sub(/^ *\[ *[0-9]+\] */, "", s); n=split(s, f, " "); if (f[n-3] ~ /X/) t += strtonum("0x" f[5]) } END { print t+0 }')
            bytes=$((bytes + b))
            case $c in buster-*)
                cm=$(readelf -p .comment $corpus/$c/$o 2>/dev/null)
                case "$cm" in *"buster tape"*) tape=$((tape+1));; *"buster direct"*) direct=$((direct+1));; *) other=$((other+1));; esac ;;
            esac
        done
        echo "$c text_bytes $bytes paths tape=$tape direct=$direct pipeline=$other"
    done
done
for c in $CONFIGS; do
    echo "binary $c speedtest1 $(size $W/bin/speedtest1-$c 2>/dev/null | tail -1 | awk '{print $1}') lua $(size $W/bin/lua-$c 2>/dev/null | tail -1 | awk '{print $1}') musl-bench $(size $W/musl-rt/bench-$c 2>/dev/null | tail -1 | awk '{print $1}')"
done
