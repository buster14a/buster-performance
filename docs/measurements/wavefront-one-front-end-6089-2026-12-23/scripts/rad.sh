#!/bin/bash
# rad.sh TREE CLANGINC OUT DRIVER [OPTION...]: the five units of wf_gate_rad with DRIVER, in parallel. A line for each: unit, exit status,
# seconds, the object's hash with its __TIME__ and __DATE__ text masked. WF_CENSUS_NAMES_DIR or WF_CENSUS_TYPES_DIR gets a census driver's rows.
tree=$1; inc=$2; out=$3; drv=$4; shift 4; export tree inc out drv LC_ALL=C; mkdir -p "$out"
one() {
  u=$1; shift; n=$(basename $u); cd "$tree/build" || exit 1
  [ -n "$WF_CENSUS_NAMES_DIR" ] && export WF_CENSUS_LIST=1 WF_CENSUS_UNIT=$n.c WF_CENSUS_NAMES=$WF_CENSUS_NAMES_DIR/rad.$n.tsv
  [ -n "$WF_CENSUS_TYPES_DIR" ] && export WF_CENSUS_UNIT=$n.c WF_CENSUS_TYPES=$WF_CENSUS_TYPES_DIR/rad.$n.tsv
  t=$(date +%s.%N)
  timeout 250 $drv -c -w -O2 "$@" -mcx16 -DBUILD_DEBUG=1 -D_GNU_SOURCE -D_USE_MATH_DEFINES -Dstrdup=_strdup -Dgnu_printf=printf -DLNX_WM_ICON=1 \
    '-DBUILD_GIT_HASH="5b0d5f6"' -DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103 -nostdinc -I../src -I../local $(pkg-config --cflags freetype2) \
    -isystem "$inc" -isystem /usr/include/x86_64-linux-gnu -isystem /usr/include ../src/$u.c -o "$out/$n.o" > "$out/$n.log" 2>&1
  s=$?; h=-; [ -f "$out/$n.o" ] && h=$(sed -E 's/[0-2][0-9]:[0-5][0-9]:[0-5][0-9]/hh:mm:ss/g' "$out/$n.o" | sha256sum | cut -c1-12)
  printf '%s\t%s\t%.1f\t%s\n' $n $s $(echo "$(date +%s.%N) - $t" | bc) $h
}
export -f one
printf '%s\n' metagen/metagen_main raddbg_server/raddbg_server_main radbin/radbin_main linker/lnk raddbg/raddbg_main | xargs -P 4 -I{} bash -c 'one "$@"' _ {} "$@"
