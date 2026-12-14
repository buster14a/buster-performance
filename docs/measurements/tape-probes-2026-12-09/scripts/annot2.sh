#!/usr/bin/env bash
cd -- "$(dirname -- "$0")"
export EXCLUSIVE_OWNER=claude-tape-probes EXCLUSIVE_TITLE='tape path scaling probes' EXCLUSIVE_LINK=https://claude.ai/code/session_01TiDLntrHihLRyddv51fbsu
mkdir -p annot2
C=./compiler-5edd8062.baked
for k in decl_only:40000:tape_cc_library_declaration decl_only:40000:check_driver_tape_library_prototype assign_neg:200000:tape_cc_reduce null_assign:200000:tape_cc_expr def_empty:80000:tape_idents_grow def_empty:80000:front_line_word fnptr_table:200000:tape_cc_constant glibc_assert:40000:front_plan_use glibc_assert:40000:front_raw_token sizeof_array:100000:tape_cc_operand_slow def_fn2:80000:front_define_from def_dec:80000:front_number def_str:80000:front_lex_line printf_plain:100000:tape_cc_call bmemset:100000:check_driver_tape_feature; do
    IFS=: read -r kind n symbol <<< "$k"
    ANNOT_TOP=30 ~/buster-fast-bench/exclusive.sh timeout -k 5 120 ./annot.sh $C $kind $n $symbol > annot2/$kind.$symbol.txt 2>&1
done
echo done > annot2.done
