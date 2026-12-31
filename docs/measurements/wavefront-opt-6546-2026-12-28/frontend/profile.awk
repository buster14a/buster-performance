# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Disjoint assembler-symbol sets. A caller owns its inlined code.
# Run as awk -v key=... -f profile.awk < short-list.tsv.
BEGIN { OFS="\t" }
NR == 1 { if (NF != 4 || $1 != "function") exit 1; next }
{
    if (NF != 4 || $4 != $3 - $2 || seen[$1]++ || $2 + $3 == 0) exit 1
    b += $2
    h += $3
    if ($1 ~ /^wf_opt_(parse_|record_file_decl|record_typedef_struct|record_struct_fields|can_defer_decl|materialize_all_pending|materialize_deps_in_range|materialize_ident|find_matching_rparen|param_declarator|type_from_wftype)/) {
        if ($3) exit 2
        removed += $2
    } else if ($1 ~ /^wf_opt_(project|note_decl|note_file|note_record|note_param_quals|note_result_quals|binding_type|field_type|ident_type|resolve_ident|resolve_field|param_type|touch_struct|use_typedef|use_expr_decl|alias_layer|alias_matches|materialize_proto)/) {
        if ($2) exit 3
        new += $3
    } else if ($1 == "wf_opt_intern_type" || $1 == "wf_opt_make_func") {
        intern += $2
        next_intern += $3
    } else {
        rest += $2
        next_rest += $3
    }
}
END {
    if (NR <= 1 || !key || b != removed + intern + rest || h != new + next_intern + next_rest) exit 4
    print key,b,h,NR-1,removed+0,new+0,intern+0,next_intern+0,rest,next_rest
}
