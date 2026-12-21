#!/usr/bin/env bash
# summarize.sh NAME TAB TXT BIN [ENG_BASE]: every table of one census into results/NAME.*
set -uo pipefail
W=${W:-$PWD}
R=${R:-$PWD/results}
cd "$W"
n=$1; tab=$2; txt=$3; bin=$4; base=${5:-5dfe00}
python3 tool/analyze.py $tab $txt $bin $R/$n > $R/$n.totals.txt 2>&1
python3 tool/prov.py $tab $txt $bin > $R/$n.stack-provenance.txt 2>&1
python3 tool/fields.py $tab $txt $bin engine_layout.txt $base > $R/$n.engine-fields.txt 2>&1
python3 tool/levels.py $tab $txt $bin > $R/$n.levels.txt 2>&1
python3 tool/byfile.py $tab $txt $bin fn_file.tsv > $R/$n.by-file.txt 2>&1
python3 tool/ipa.py $tab $txt $bin $R/$n > $R/$n.save-placement.txt 2>&1
ls -la $R/$n.* | awk '{print $5, $9}' | sed "s#$R/##"
