#!/bin/bash
# account.sh SOURCE: whether each definition of the linker and its tests is there again: build/compiler's units and buster-ld before the move, against the new files as units.
# A table of `modules` holds 32 programs, so the new files come in parts.
S=/tmp/claude-0/s/807251852245/scratchpad; M=$S/m4a; A=$1; T=/home/user/wt-mod4b
R=$(grep -h "define BUSTER_FOREIGN_ARENA_BYTES" $1/src/buster/app/ld.c | sed "s/^#define \([A-Z_]*\) \(.*\)$/-D\1=\2/;s/ //g")
F="@zen5 -fwrapv -funsigned-char -D_GNU_SOURCE"
sed -n '/^flags/,/^area/p' $M/table.txt | grep -v "^area\|^program" > $M/flags.txt
sed -n '/^area base/,/^area tests/p' $M/table.txt | grep -v "^area tests" > $M/areas.txt
{ cat $M/flags.txt
  for u in driver:main link:main_unit_link executable:main_unit_executable dynamic:main_unit_dynamic; do echo "program compiler/${u%%:*} src/buster/app/${u##*:}.c $F -DBUSTER_HOST_STATIC=1"; done
  echo "program ld/all src/buster/app/ld.c $F"; cat $M/areas.txt; echo "area tests"; grep "^module T_" $M/table.txt; } > $M/old-table.txt
cd $T; { for f in $(ls src/buster/linker/*.c src/tests/linker/*.c src/tests/process.c src/*/tools/dev/{call_graph,profile,parallel}.c | grep -v "tests/linker/\(client\|daemon\)\.c"); do n=$(echo ${f%.c} | tr / .)
      case $f in *buster/linker/daemon*) ;; *) echo "program compiler/$n $f $F -DBUSTER_HOST_STATIC=1";; esac
      case $f in src/buster/*) echo "program ld/$n $f $F -DBUSTER_LD_DAEMON=1 $R";; esac; done; } > $M/new-programs.txt
rm -f $M/part.*; split -l 27 -d $M/new-programs.txt $M/part.
for p in $M/part.??; do { cat $M/flags.txt $p; echo "area base"; echo "module all $(ls src/buster/*.[ch] src/buster/linker/*.[ch] | tr '\n' ' ')"; echo "area tests"; echo "module tests $(ls src/tests/linker/*.[ch] src/tests/*.[ch] src/*/tools/dev/{call_graph,profile,parallel}*.[ch] | grep -v "linker/\(client\|daemon\)\.c" | tr '\n' ' ')"; } > $p.table; done
cd $A; build/modules --table $M/old-table.txt raw > $M/a4-old.txt || exit 1
ls $M/part.?? | xargs -P 3 -I{} sh -c "build/modules --table {}.table --root $T raw > {}.raw || exit 255" || exit 1; cat $M/part.??.raw > $M/a4-new.txt
sed 's/^units compiler$/units compiler ld/' $T/src/buster/tools/ci/restructure.linker.names > $M/account.names
$T/build/restructure --names $M/account.names account . $M/a4-old.txt $T $M/a4-new.txt > $M/account4b.out 2>&1; echo "exit $?"; tail -1 $M/account4b.out; grep -c . $M/account4b.out
