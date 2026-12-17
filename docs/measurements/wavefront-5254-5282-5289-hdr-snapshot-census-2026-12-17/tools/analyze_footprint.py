#!/usr/bin/env python3
"""Compute exact Measurement 2 post-header WfEngine serialized footprint across all 8 corpora."""
import csv
import math
import os
import statistics
import sys

DATA = sys.argv[1]

def load_audit(path):
    by_unit = {}
    with open(path, "r", encoding="utf-8") as f:
        for r in csv.DictReader(f, delimiter="\t"):
            u = r["unit"]
            sk = r["snap_kind"]
            d = {k: (v if k in ("unit", "snap_kind") else int(v)) for k, v in r.items()}
            by_unit.setdefault(u, {})[sk] = d
    return by_unit

def combine_pure_post_hdr(snaps, unit_name):
    """
    Combine exact post-header frontend + FILE_SCOPE state:
    - For contiguous-preamble units (stdio_main, raddbg, radbin, lnk, lua33, musl1336):
      * FE_PRE captures pure post-header frontend tables (idents, str_pool, T1/L2, macros, pp_toks, mac_fast)
        BEFORE any main-.c or .c-include token is lexed/interned/PP'd!
      * FS_PRE captures pure post-header FILE_SCOPE tables (binds, structs, fields, members, arr_info, fn_sigs,
        lazy_protos, lazy_structs, lazy_toks, inl_defs, inl_toks) BEFORE any main-.c or .c-include FS item!
      * Note: on large multi-tile unity preambles (raddbg, radbin, lnk), FE_PRE and FS_PRE are nearly identical
        (within <= 1 tile boundary). Taking FE tables from FE_PRE and FS tables from FS_PRE avoids 1-tile main-.c
        macro spillover on small units (lua33/musl1336) while capturing all header FILE_SCOPE decls!
    - For interleaved-preamble units where main-file typedefs precede the first #include (shell, sqlite3):
      * Use FIRST_FN (exact state immediately before the first function body) AND also log UNIT_END delta!
    """
    fe = snaps["FE_PRE"]
    fs = snaps["FS_PRE"]
    fn = snaps["FIRST_FN"]
    en = snaps["UNIT_END"]

    if unit_name in ("sqlite3", "shell"):
        # shell has 2 typedefs on L61-62 before L152 #include; sqlite3 has 8 tokens before #include.
        # FIRST_FN is the exact state after the header preamble and right before the first function body.
        fe_src = fn
        fs_src = fn
        mode = "FIRST_FN"
    elif en["uniq_h"] == 0:
        fe_src = fe
        fs_src = fs
        mode = "NO_HDR"
    else:
        fe_src = fe
        fs_src = fs
        mode = "FE_PRE+FS_PRE"

    c = dict(en)
    c["mode"] = mode
    # Frontend fields from fe_src
    for k in [
        "ident_cnt", "ident_delta", "str_pool_used", "ident_spell_b", "ident_spell_src_b", "src_arena_h_b",
        "t1s_live", "t1s_occ", "t1s_cap_b", "t1m_live", "t1m_occ", "t1m_cap_b",
        "t1l_live", "t1l_cap_b", "l2_live", "l2_occ", "l2_cap_b",
        "mac_cnt", "mac_delta", "pp_tok", "pp_param", "pp_hs", "pp_fdep", "pp_pdep",
        "pp_tmpl", "pp_bc", "mac_fast_id", "bloom_nz", "i64", "f64", "hdr_cache", "hdr_exp_toks",
    ]:
        c[k] = fe_src[k]
    # Backend / FILE_SCOPE fields from fs_src
    for k in [
        "binds_live", "tag_live", "tyex_live", "sym_id_live", "sym_cnt",
        "structs", "sfields", "memb_slots", "memb_occ", "memb_cap_b",
        "arrs", "fn_sigs", "fn_sig_ext", "lazy_protos", "lazy_structs", "lazy_toks",
        "inl_defs", "inl_params", "inl_toks",
    ]:
        c[k] = fs_src[k]
    # Ensure ident_cnt >= max(fe, fs) only if fs_src needed extra idents (never overwrite pure fe idents, just track)
    c["fs_ident_cnt"] = fs_src["ident_cnt"]
    c["fn_hdr_cache"] = fn["hdr_cache"]
    return c

def compute_bytes(c):
    """Exact System V x86-64 ABI byte breakdown matching c_wavefront_base.h."""
    nid = c["ident_cnt"]
    nid_d = c["ident_delta"]
    nmac = c["mac_cnt"]
    nmac_d = c["mac_delta"]

    # 1. idents + str_pool (cross-process requires packed ident_spell_b, NOT just str_pool_used!)
    ident_meta_b = nid * 6  # ident_str_off(4) + ident_str_len(2)
    ident_str_pool_only_b = ident_meta_b + c["str_pool_used"]
    ident_packed_b = ident_meta_b + c["ident_spell_b"]

    # 2. T1S / T1M / T1L / L2 hash tables
    t1s_packed_b = c["t1s_live"] * 16   # k(8) + dk(8)
    t1m_packed_b = c["t1m_live"] * 32   # WfT1Entry(32)
    t1l_packed_b = c["t1l_live"] * 64   # WfT1LongEntry(64)
    l2_packed_b  = c["l2_live"] * 8     # hash(4) + id_len(4)
    t1_all_packed_b = t1s_packed_b + t1m_packed_b + t1l_packed_b + l2_packed_b

    t1_occ_sets_b = (c["t1s_occ"] + c["t1m_occ"] + c["t1l_live"] + c["l2_occ"]) * 64
    t1_flat_mmap_b = c["t1s_cap_b"] + c["t1m_cap_b"] + c["t1l_cap_b"] + c["l2_cap_b"]

    # 3. macros + pp_toks + mac_fast + PP pools + literals + bloom + bitsets + hdr_cache
    # WfMacro(48) + macro_def_hash(8) + macro_flat_dep(4) + macro_ident_id(4) + macro_pdep(4) = 68B
    # macro_of_ident: sparse (id4 + mid2 = 6B) or dense (nid * 2B)
    macros_b = nmac * 68 + nmac * 6
    # WfMacFast(8) * nmac + mac_fast_id sparse (id4 + WfMacFast8 = 12B) * live
    mac_fast_b = nmac * 8 + c["mac_fast_id"] * 12
    mac_fast_dense_b = nmac * 8 + nid * 8
    # pp_tok: kind(1)+len(1)+flags(1)+data(4) = 7B
    pp_toks_b = (
        c["pp_tok"] * 7
        + c["pp_param"] * 4
        + c["pp_hs"] * 4
        + c["pp_fdep"] * 4
        + c["pp_pdep"] * 8
        + c["pp_tmpl"] * 32
        + c["pp_bc"] * 4
    )
    pp_aux_b = (
        c["bloom_nz"] * 12              # sparse bloom words (flat = 4096B)
        + 3 * ((nid + 7) // 8)          # is_macro_bits, is_defined_bits, pp_plan_dep_bits
        + c["i64"] * 13                 # val(8)+type(4)+is_ll(1)
        + c["f64"] * 9                  # val(8)+is_f32(1)
        + c["hdr_cache"] * 56           # WfHdrCacheEntry(56)
    )
    macros_pp_total_b = macros_b + mac_fast_b + pp_toks_b + pp_aux_b

    # 4. Header expanded token stream (#5282 replay payload: kind(1) + data(4) = 5B/tok)
    hdr_exp_tok_b = c["hdr_exp_toks"] * 5

    # 5. Backend / FILE_SCOPE decl + type state (#5254 / #5289)
    # binds: sparse (id4 + WfBind8 = 12B) vs dense (nid * 8B)
    binds_sparse_b = c["binds_live"] * 12
    binds_dense_b = nid * 8
    binds_b = min(binds_sparse_b, binds_dense_b)
    per_id_decl_b = (
        c["tag_live"] * 8               # id(4) + tag_struct_id(4)
        + c["tyex_live"] * 5            # id(4) + ident_ty_extra(1)
        + c["sym_id_live"] * 8          # id(4) + ident_sym_idx(4)
        + c["sym_cnt"] * 16             # WfObjSym(16)
    )
    structs_b = c["structs"] * 24       # WfStructInfo(24)
    sfields_b = c["sfields"] * 20       # WfStructField(20)
    members_live_b = c["memb_slots"] * 16
    members_occ_b = c["memb_occ"] * 64  # occupied 64B WfMemberSet cache lines (as wf_pre_capture saves)
    members_flat_b = c["memb_cap_b"]    # 524,288B flat table
    arr_info_b = c["arrs"] * 18         # WfArrayInfo(16) + arr_ht_slots(2)
    fn_sigs_b = c["fn_sigs"] * 36 + c["fn_sig_ext"] * 4
    lazy_protos_b = c["lazy_protos"] * 22  # WfLazyProto(16) + fn_proto_idx sparse(6)
    lazy_structs_b = c["lazy_structs"] * 16  # WfLazyStruct(16)
    lazy_toks_b = c["lazy_toks"] * 5    # kind(1) + data(4)
    inl_b = c["inl_defs"] * 32 + c["inl_params"] * 8 + c["inl_toks"] * 5

    fs_decl_packed_b = (
        binds_b + per_id_decl_b + structs_b + sfields_b + members_occ_b
        + arr_info_b + fn_sigs_b + lazy_protos_b + lazy_structs_b + lazy_toks_b + inl_b
    )

    # Totals:
    # (a) #5282 macro + PP + header-token state (compositional per-header cache)
    #     Needs ident spellings + macros/PP/literals + expanded header token stream (no FILE_SCOPE tables)
    tot_5282_packed_b = ident_packed_b + macros_pp_total_b + hdr_exp_tok_b
    # (b1) #5254 / #5289 full post-FILE_SCOPE packed state (no header token stream needed; packed T1/L2/members)
    tot_5254_packed_b = ident_packed_b + t1_all_packed_b + macros_pp_total_b + fs_decl_packed_b
    # (b1b) #5254 packed WITHOUT T1/L2 (if T1/L2 rebuilt lazily or only ident_str_pool re-inserted on demand)
    tot_5254_nohash_b = ident_packed_b + macros_pp_total_b + fs_decl_packed_b
    # (b2) #5254 / #5289 direct-mmap flat image (flat T1S/T1M/T1L/L2/members + dense per-ident arrays)
    tot_5254_mmap_b = (
        ident_packed_b + t1_flat_mmap_b
        + (macros_b + mac_fast_dense_b + pp_toks_b + (pp_aux_b - c["bloom_nz"] * 12 + 4096))
        + (binds_dense_b + per_id_decl_b + structs_b + sfields_b + members_flat_b
           + arr_info_b + fn_sigs_b + lazy_protos_b + lazy_structs_b + lazy_toks_b + inl_b)
    )

    return {
        "ident_packed_b": ident_packed_b,
        "ident_str_pool_only_b": ident_str_pool_only_b,
        "t1s_packed_b": t1s_packed_b,
        "t1m_packed_b": t1m_packed_b,
        "t1l_packed_b": t1l_packed_b,
        "l2_packed_b": l2_packed_b,
        "t1_all_packed_b": t1_all_packed_b,
        "t1_occ_sets_b": t1_occ_sets_b,
        "t1_flat_mmap_b": t1_flat_mmap_b,
        "macros_b": macros_b,
        "mac_fast_b": mac_fast_b,
        "pp_toks_b": pp_toks_b,
        "pp_aux_b": pp_aux_b,
        "macros_pp_total_b": macros_pp_total_b,
        "hdr_exp_tok_b": hdr_exp_tok_b,
        "binds_b": binds_b,
        "per_id_decl_b": per_id_decl_b,
        "structs_b": structs_b,
        "sfields_b": sfields_b,
        "members_live_b": members_live_b,
        "members_occ_b": members_occ_b,
        "members_flat_b": members_flat_b,
        "arr_info_b": arr_info_b,
        "fn_sigs_b": fn_sigs_b,
        "lazy_protos_b": lazy_protos_b,
        "lazy_structs_b": lazy_structs_b,
        "lazy_toks_b": lazy_toks_b,
        "inl_b": inl_b,
        "fs_decl_packed_b": fs_decl_packed_b,
        "tot_5282_packed_b": tot_5282_packed_b,
        "tot_5254_nohash_b": tot_5254_nohash_b,
        "tot_5254_packed_b": tot_5254_packed_b,
        "tot_5254_mmap_b": tot_5254_mmap_b,
    }

single = load_audit(os.path.join(DATA, "audit_single.tsv"))
lua33 = load_audit(os.path.join(DATA, "audit_lua33.tsv"))
musl1336 = load_audit(os.path.join(DATA, "audit_musl1336.tsv"))

def fmt_kb(b):
    if b >= 1024 * 1024:
        return f"{b / (1024 * 1024):.2f} MB"
    return f"{b / 1024:.1f} KB"

print("=== SINGLE-TU CORPORA POST-HEADER FOOTPRINT ===")
hdr = f"{'corpus':10s} {'mode':13s} {'uniqH':>5s} {'srcH':>8s} {'idents':>6s} {'id+sp':>8s} {'T1+L2_pk':>9s} {'T1_flat':>8s} {'mac+PP':>8s} {'hdrTok':>8s} {'FS_decl':>8s} | {'#5282':>8s} {'#5254_noH':>9s} {'#5254_pk':>9s} {'#5254_mm':>9s}"
print(hdr)
print("-" * len(hdr))

floor_specs = []

for name in ["stdio_main", "sqlite3", "shell", "raddbg", "radbin", "lnk"]:
    c = combine_pure_post_hdr(single[name], name)
    b = compute_bytes(c)
    print(f"{name:10s} {c['mode']:13s} {c['uniq_h']:5d} {fmt_kb(c['uniq_h_bytes']):>8s} {c['ident_cnt']:6d} {fmt_kb(b['ident_packed_b']):>8s} {fmt_kb(b['t1_all_packed_b']):>9s} {fmt_kb(b['t1_flat_mmap_b']):>8s} {fmt_kb(b['macros_pp_total_b']):>8s} {fmt_kb(b['hdr_exp_tok_b']):>8s} {fmt_kb(b['fs_decl_packed_b']):>8s} | {fmt_kb(b['tot_5282_packed_b']):>8s} {fmt_kb(b['tot_5254_nohash_b']):>9s} {fmt_kb(b['tot_5254_packed_b']):>9s} {fmt_kb(b['tot_5254_mmap_b']):>9s}")
    floor_specs.append((name, c["uniq_h"], b["tot_5282_packed_b"], b["tot_5254_nohash_b"], b["tot_5254_packed_b"], b["tot_5254_mmap_b"]))

print("\n=== MULTI-UNIT CORPORA (Lua 33, musl 1,336) ===")
for cname, data in [("lua33", lua33), ("musl1336", musl1336)]:
    items = []
    for u, snaps in sorted(data.items()):
        c = combine_pure_post_hdr(snaps, u)
        b = compute_bytes(c)
        items.append((u, c, b))
    items.sort(key=lambda x: x[2]["tot_5254_packed_b"])
    n = len(items)
    med_u, med_c, med_b = items[n // 2]
    p90_u, p90_c, p90_b = items[int(n * 0.90)]
    max_u, max_c, max_b = items[-1]
    sum_uh = sum(x[1]["uniq_h"] for x in items)
    sum_5282 = sum(x[2]["tot_5282_packed_b"] for x in items)
    sum_5254_noh = sum(x[2]["tot_5254_nohash_b"] for x in items)
    sum_5254_pk = sum(x[2]["tot_5254_packed_b"] for x in items)
    sum_5254_mm = sum(x[2]["tot_5254_mmap_b"] for x in items)
    print(f"\n[{cname}] n={n} units | sum_uniqH={sum_uh} (mean={sum_uh/n:.1f}/unit)")
    for tag, u, c, b in [("median", med_u, med_c, med_b), ("p90", p90_u, p90_c, p90_b), ("max", max_u, max_c, max_b)]:
        print(f"  {tag:6s} ({u:18s}): uniqH={c['uniq_h']:3d} id={c['ident_cnt']:4d} id+sp={fmt_kb(b['ident_packed_b']):>7s} T1pk={fmt_kb(b['t1_all_packed_b']):>7s} macPP={fmt_kb(b['macros_pp_total_b']):>7s} hTok={fmt_kb(b['hdr_exp_tok_b']):>7s} FS={fmt_kb(b['fs_decl_packed_b']):>7s} | #5282={fmt_kb(b['tot_5282_packed_b']):>7s} #5254_noH={fmt_kb(b['tot_5254_nohash_b']):>7s} #5254_pk={fmt_kb(b['tot_5254_packed_b']):>7s} #5254_mm={fmt_kb(b['tot_5254_mmap_b']):>7s}")
    print(f"  SUM across {n} units: #5282={fmt_kb(sum_5282)} | #5254_noH={fmt_kb(sum_5254_noh)} | #5254_pk={fmt_kb(sum_5254_pk)} | #5254_mm={fmt_kb(sum_5254_mm)}")

print("\n=== DETAILED COMPONENT BREAKDOWN (SINGLE + MEDIAN LUA/MUSL) ===")
for name, c, b in (
    [(k, combine_pure_post_hdr(single[k], k), compute_bytes(combine_pure_post_hdr(single[k], k))) for k in ["stdio_main", "sqlite3", "shell", "raddbg", "radbin", "lnk"]]
    + [(f"lua33_med({sorted([(u, compute_bytes(combine_pure_post_hdr(s, u))['tot_5254_packed_b']) for u, s in lua33.items()], key=lambda x:x[1])[16][0]})",
        combine_pure_post_hdr(lua33[sorted([(u, compute_bytes(combine_pure_post_hdr(s, u))['tot_5254_packed_b']) for u, s in lua33.items()], key=lambda x:x[1])[16][0]], "lua"),
        compute_bytes(combine_pure_post_hdr(lua33[sorted([(u, compute_bytes(combine_pure_post_hdr(s, u))['tot_5254_packed_b']) for u, s in lua33.items()], key=lambda x:x[1])[16][0]], "lua")))]
    + [(f"musl_med({sorted([(u, compute_bytes(combine_pure_post_hdr(s, u))['tot_5254_packed_b']) for u, s in musl1336.items()], key=lambda x:x[1])[668][0]})",
        combine_pure_post_hdr(musl1336[sorted([(u, compute_bytes(combine_pure_post_hdr(s, u))['tot_5254_packed_b']) for u, s in musl1336.items()], key=lambda x:x[1])[668][0]], "musl"),
        compute_bytes(combine_pure_post_hdr(musl1336[sorted([(u, compute_bytes(combine_pure_post_hdr(s, u))['tot_5254_packed_b']) for u, s in musl1336.items()], key=lambda x:x[1])[668][0]], "musl")))]
):
    print(f"\n[{name}] (mode={c['mode']}, uniq_h={c['uniq_h']}, uniq_h_bytes={c['uniq_h_bytes']}, hdr_exp_toks={c['hdr_exp_toks']})")
    print(f"  idents+str: cnt={c['ident_cnt']} (delta={c['ident_delta']}), str_pool={c['str_pool_used']}B, spell_all={c['ident_spell_b']}B (in_src={c['ident_spell_src_b']}B) -> packed={b['ident_packed_b']}B")
    print(f"  T1/L2     : t1s={c['t1s_live']}({b['t1s_packed_b']}B), t1m={c['t1m_live']}({b['t1m_packed_b']}B), t1l={c['t1l_live']}({b['t1l_packed_b']}B), l2={c['l2_live']}({b['l2_packed_b']}B) | packed={b['t1_all_packed_b']}B, occ_sets={b['t1_occ_sets_b']}B, flat_mmap={b['t1_flat_mmap_b']}B")
    print(f"  macros+PP : mac={c['mac_cnt']}(d={c['mac_delta']},{b['macros_b']}B), mac_fast_id={c['mac_fast_id']}({b['mac_fast_b']}B), pp_tok={c['pp_tok']}/tmpl={c['pp_tmpl']}/bc={c['pp_bc']}({b['pp_toks_b']}B), aux={b['pp_aux_b']}B -> total={b['macros_pp_total_b']}B")
    print(f"  hdr_toks  : {c['hdr_exp_toks']} toks -> {b['hdr_exp_tok_b']}B")
    print(f"  binds+sym : binds={c['binds_live']}({b['binds_b']}B), tag={c['tag_live']}, tyex={c['tyex_live']}, sym={c['sym_cnt']} -> {b['binds_b']+b['per_id_decl_b']}B")
    print(f"  structs   : structs={c['structs']}({b['structs_b']}B), fields={c['sfields']}({b['sfields_b']}B), memb_slots={c['memb_slots']}/occ={c['memb_occ']}({b['members_occ_b']}B, flat={b['members_flat_b']}B)")
    print(f"  arr/sigs  : arr={c['arrs']}({b['arr_info_b']}B), fn_sigs={c['fn_sigs']}+ext={c['fn_sig_ext']}({b['fn_sigs_b']}B)")
    print(f"  lazy      : protos={c['lazy_protos']}({b['lazy_protos_b']}B), structs={c['lazy_structs']}({b['lazy_structs_b']}B), toks={c['lazy_toks']}({b['lazy_toks_b']}B)")
    print(f"  inlines   : defs={c['inl_defs']}, params={c['inl_params']}, toks={c['inl_toks']} -> {b['inl_b']}B")
    print(f"  TOTALS    : #5282={b['tot_5282_packed_b']}B | #5254_noHash={b['tot_5254_nohash_b']}B | #5254_packed={b['tot_5254_packed_b']}B | #5254_mmap={b['tot_5254_mmap_b']}B")
