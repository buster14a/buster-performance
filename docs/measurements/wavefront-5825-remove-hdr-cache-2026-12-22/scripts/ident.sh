# usage: ident.sh INPUTS BASE_CC HEAD_CC OUT : objects of base and head, every unit alone and in batches (given and reversed order)
set -eu; I=$1; O=$4; . "$(dirname "$0")/corp.sh"; rm -rf $O
run() { # arm cc
  a=$O/$1; cc=$2; mkdir -p $a/{sql,rad,x} 
  for s in lua musl ct; do mkdir -p $a/$s-one $a/$s-batch $a/$s-rev $a/$s-nopool $a/$s-flat; done
  $cc "${sqf[@]}" $corpus/sqlite/sqlite3.c -o $a/sql/sqlite3.o
  # RAD objects hold __TIME__: LD-free freeze is not available, so retry in ident via cmp below
  for u in raddbg/raddbg_main radbin/radbin_main linker/lnk linker/rdi_from_pdb x; do [ -f $I/raddebugger/src/$u.c ] || continue; (cd $rb; $cc "${radf[@]}" ../src/$u.c -o $a/rad/$(basename $u).o); done
  for s in lua musl ct; do
    case $s in lua) f=("${luaf[@]}"); u=("${lua_files[@]}");; musl) f=("${muslf[@]}"); u=("${musl_files[@]}");; ct) f=(-w -c); u=("${ct_files[@]}");; esac
    for x in "${u[@]}"; do b=$(basename $x .c); $cc "${f[@]}" $x -o $a/$s-one/$b.o || echo "$s $b rc=$?" >> $a/x/fail; done
    (cd $a/$s-batch; $cc "${f[@]}" "${u[@]}"); (cd $a/$s-nopool; $cc --no-preamble-pool "${f[@]}" "${u[@]}"); (cd $a/$s-flat; $cc --no-hdr-compose "${f[@]}" "${u[@]}")
    mapfile -t r < <(printf '%s\n' "${u[@]}" | tac); (cd $a/$s-rev; $cc "${f[@]}" "${r[@]}")
  done; }
(run base $2)& p=$!; run head $3; wait $p
for d in $(ls $O/base); do n=0; bad=0; for f in $O/base/$d/*; do [ -f $f ] || continue; n=$((n+1)); cmp -s $f $O/head/$d/$(basename $f) || { bad=$((bad+1)); echo "DIFF $d/$(basename $f)"; }; done; echo "$d: $n compared, $bad differ, head has $(ls $O/head/$d | wc -l)"; done
for s in lua musl ct; do diff -rq $O/head/$s-one $O/head/$s-batch > /dev/null && echo "$s head single==batch" || echo "$s head single!=batch"; done
