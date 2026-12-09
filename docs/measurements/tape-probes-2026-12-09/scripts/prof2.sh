#!/usr/bin/env bash
cd -- "$(dirname -- "$0")"
export EXCLUSIVE_OWNER=claude-tape-probes EXCLUSIVE_TITLE='tape path scaling probes' EXCLUSIVE_LINK=https://claude.ai/code/session_01TiDLntrHihLRyddv51fbsu
mkdir -p prof2
C=./compiler-5edd8062
~/buster-fast-bench/exclusive.sh timeout -k 5 60 env BUSTER_EXIT_HELPER=0 $C bake-tables $C.baked > prof2/bake.log 2>&1; chmod +x $C.baked 2>/dev/null
for k in assign_pos:200000 assign_neg:200000 null_assign:200000 zero_assign:200000 sizeof_array:100000 const_use:200000 cast_plain:100000 cast_none:100000 glibc_assert:40000 musl_assert:40000 def_fn2:80000 def_empty:80000 def_dec:80000 def_str:80000 fnptr_table:200000 addr_table:200000 bmemset:100000 babs:100000 bprintf:100000 printf_plain:100000 enum_plain:80000 if_num:40000 decl_only:40000 str_table_distinct:200000 block_decl:100000 block_plain:100000 elseif250:200000 local_use:200000 unsigned_suffix:200000 char_cmp:100000; do
    kind=${k%%:*}; n=${k##*:}
    IPS_TOP=22 ~/buster-fast-bench/exclusive.sh timeout -k 5 100 ./ips.sh $C $kind $n > prof2/$kind.txt 2>&1
done
if [ -x $C.baked ]; then
    ~/buster-fast-bench/exclusive.sh timeout -k 5 150 ./run.sh $C.baked baked.tsv assign_neg:50000 null_assign:50000 bmemset:50000 def_fn2:20000 def_empty:20000 glibc_assert:20000 sizeof_array:50000 fnptr_table:50000 elseif250:50000 enum_plain:20000 > /dev/null 2>&1
    PROBE_MODE=-S ~/buster-fast-bench/exclusive.sh timeout -k 5 150 ./run.sh $C.baked baked-s.tsv nest_parens:100 returns:50000 bswap:30000 struct_copy:20000 bitfields:20000 ifs:50000 longstring:10000 spaces:50000 > /dev/null 2>&1
fi
echo done > prof2.done
