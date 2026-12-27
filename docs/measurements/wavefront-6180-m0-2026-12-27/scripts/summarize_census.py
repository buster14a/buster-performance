#!/usr/bin/env python3
"""Summarize per-corpus M0 census TSV files from buster-cc-census."""
import glob
import os
import sys

COLS = [
    'unit',
    'src_bytes', 'hdr_bytes', 'vfs_hdrs', 'toks_lexed', 'special_nonpos', 'line_dirs',
    'lazy_tot', 'lazy_s8', 'lazy_esc',
    'mops', 'insns', 'text_bytes', 'labels', 'branches', 'switch_tbls', 'realign_fns', 'cpuid_borrows', 'cx16_borrows',
    'rows_full', 'rows_fold', 'rows_stmt', 'mark_r1', 'mark_r2', 'mark_r3', 'mark_r4', 'unmarked', 'cand_lbls', 'reached_jmps',
    'line_base_b', 'line_m3_14_b', 'line_m2_12_b', 'line_m1_10_b', 'line_m1_8_b', 'line_0_8_b', 'line_fold_b',
    'alone_base', 'alone_addr', 'alone_col', 'alone_line', 'alone_tog', 'alone_file', 'alone_m1_10', 'alone_m1_8',
    'win16_rnds', 'win32_rnds', 'win32_reloads',
    'funcs_def', 'funcs_gt2m', 'frames_gt1m', 'max_frame', 'names_ge64',
    'params_tot', 'p_reg', 'p_mem', 'p_stk', 'locals_tot', 'l_reg', 'l_mem', 'l_vla',
    'fb_s1', 'fb_s2', 'fb_s3', 'scopes_tot', 'scopes_nonempty', 'globals_def', 'globals_tls', 'goto_lbls',
    'decl_structs', 'used_structs', 'decl_fields', 'used_fields', 'decl_tdefs', 'used_tdefs', 'types_fit_64k',
    'plain_obj_b', 'eh_fdes', 'm5_eh_delta_b', 'type_ref4_b', 'type_ref2_b', 'dbg_base_b', 'dbg_compact_b',
    'inline_name_b', 'uniq_names', 'uniq_name_b',
    'hot_slab_b', 'work_slab_b', 'dense_slab_b', 'slab_b', 'rss_kb', 'huge_kb', 'minflt',
]


def load_tsv(path):
    rows = []
    with open(path) as f:
        for line in f:
            parts = line.rstrip('\n').split('\t')
            if len(parts) != len(COLS):
                raise RuntimeError(f'{path}: got {len(parts)} cols, expected {len(COLS)}')
            d = {'unit': parts[0]}
            for k, v in zip(COLS[1:], parts[1:]):
                d[k] = int(v)
            rows.append(d)
    return rows


def agg(rows):
    out = {'units': len(rows)}
    for k in COLS[1:]:
        if k in ('max_frame', 'rss_kb', 'huge_kb', 'hot_slab_b', 'work_slab_b', 'dense_slab_b', 'slab_b'):
            out[k] = max(r[k] for r in rows) if rows else 0
        elif k == 'types_fit_64k':
            out[k] = sum(1 for r in rows if r[k] == 0) # count of units EXCEEDING 64 KiB
        else:
            out[k] = sum(r[k] for r in rows)
    out['max_plain_obj'] = max((r['plain_obj_b'] for r in rows), default=0)
    out['max_tot_base'] = max((r['plain_obj_b'] + r['dbg_base_b'] + r['m5_eh_delta_b'] for r in rows), default=0)
    out['max_tot_compact'] = max((r['plain_obj_b'] + r['dbg_compact_b'] + r['m5_eh_delta_b'] for r in rows), default=0)
    return out


def main():
    res_dir = sys.argv[1]
    order = ['sqlite3', 'shell', 'lua33', 'musl1336', 'ctest220', 'raddbg', 'radbin', 'lnk']
    data = {}
    for c in order:
        p = os.path.join(res_dir, f'census_{c}.tsv')
        if os.path.exists(p):
            data[c] = agg(load_tsv(p))

    print('=== 1. CODE, POSITIONS & LINE ROWS ===')
    hdr = f'{"corpus":10s} {"units":>5s} {"src_KB":>8s} {"toks":>9s} {"mops":>9s} {"insns":>9s} {"text_KB":>8s} {"rows_full":>9s} {"rows_fold":>9s} {"fold%":>6s} {"lazy_esc%":>9s} {"#line":>6s}'
    print(hdr)
    for c, d in data.items():
        fold_pct = 100.0 * (d['rows_full'] - d['rows_fold']) / max(1, d['rows_full'])
        esc_pct = 100.0 * d['lazy_esc'] / max(1, d['lazy_tot'])
        print(f'{c:10s} {d["units"]:5d} {d["src_bytes"]/1024:8.1f} {d["toks_lexed"]:9d} {d["mops"]:9d} {d["insns"]:9d} '
              f'{d["text_bytes"]/1024:8.1f} {d["rows_full"]:9d} {d["rows_fold"]:9d} {fold_pct:5.1f}% {esc_pct:8.2f}% {d["line_dirs"]:6d}')

    print('\n=== 2. LINE PACKER SWEEP (.debug_line program bytes & pack_alone escapes) ===')
    hdr2 = f'{"corpus":10s} {"base(-3,14)":>11s} {"(-3,14)1B":>10s} {"(-2,12)1B":>10s} {"(-1,10)1B":>10s} {"(-1,8)1B":>10s} {"(0,8)1B":>10s} {"fold_b":>10s} {"al_base":>8s} {"al_m1_10":>8s} {"al_m1_8":>8s}'
    print(hdr2)
    for c, d in data.items():
        print(f'{c:10s} {d["line_base_b"]:11d} {d["line_m3_14_b"]:10d} {d["line_m2_12_b"]:10d} {d["line_m1_10_b"]:10d} '
              f'{d["line_m1_8_b"]:10d} {d["line_0_8_b"]:10d} {d["line_fold_b"]:10d} {d["alone_base"]:8d} {d["alone_m1_10"]:8d} {d["alone_m1_8"]:8d}')

    print('\n=== 3. STATEMENT MARKS & WINDOW ROUNDS ===')
    hdr3 = f'{"corpus":10s} {"r1_line":>8s} {"r2_prol":>7s} {"r3_jmp":>7s} {"r4_l0":>7s} {"unmark":>8s} {"cands":>7s} {"r_jmps":>7s} {"w16_rnd":>8s} {"w32_rnd":>8s} {"w32_rld":>8s}'
    print(hdr3)
    for c, d in data.items():
        print(f'{c:10s} {d["mark_r1"]:8d} {d["mark_r2"]:7d} {d["mark_r3"]:7d} {d["mark_r4"]:7d} {d["unmarked"]:8d} '
              f'{d["cand_lbls"]:7d} {d["reached_jmps"]:7d} {d["win16_rnds"]:8d} {d["win32_rnds"]:8d} {d["win32_reloads"]:8d}')

    print('\n=== 4. FUNCTIONS, VARIABLES, SCOPES, EDGE CASES ===')
    hdr4 = f'{"corpus":10s} {"fns":>6s} {">2M":>4s} {"reali":>5s} {"cpuid":>5s} {"cx16":>4s} {"params":>7s} {"p_reg":>6s} {"p_mem":>6s} {"p_stk":>5s} {"locals":>7s} {"l_reg":>6s} {"l_mem":>6s} {"sc_ne":>6s} {"globs":>6s} {"tls":>4s} {"lbls":>5s} {"fb_s1/s2/s3":>16s}'
    print(hdr4)
    for c, d in data.items():
        fb = f'{d["fb_s1"]}/{d["fb_s2"]}/{d["fb_s3"]}'
        print(f'{c:10s} {d["funcs_def"]:6d} {d["funcs_gt2m"]:4d} {d["realign_fns"]:5d} {d["cpuid_borrows"]:5d} {d["cx16_borrows"]:4d} '
              f'{d["params_tot"]:7d} {d["p_reg"]:6d} {d["p_mem"]:6d} {d["p_stk"]:5d} {d["locals_tot"]:7d} {d["l_reg"]:6d} {d["l_mem"]:6d} '
              f'{d["scopes_nonempty"]:6d} {d["globals_def"]:6d} {d["globals_tls"]:4d} {d["goto_lbls"]:5d} {fb:>16s}')

    print('\n=== 5. TYPES, OBJECT SIZES, M5 EH_FRAME & 64 MiB CHECK ===')
    hdr5 = f'{"corpus":10s} {"st_d/u":>11s} {"fld_d/u":>13s} {"ty_r4KB":>8s} {"ty_r2KB":>8s} {">64K":>4s} {"plainMB":>8s} {"dbgB_MB":>8s} {"dbgC_MB":>8s} {"save%":>6s} {"maxTotMB":>8s} {"m5eh_KB":>8s}'
    print(hdr5)
    for c, d in data.items():
        st = f'{d["decl_structs"]}/{d["used_structs"]}'
        fl = f'{d["decl_fields"]}/{d["used_fields"]}'
        sv = 100.0 * (d['dbg_base_b'] - d['dbg_compact_b']) / max(1, d['dbg_base_b'])
        print(f'{c:10s} {st:>11s} {fl:>13s} {d["type_ref4_b"]/1024:8.1f} {d["type_ref2_b"]/1024:8.1f} {d["types_fit_64k"]:4d} '
              f'{d["plain_obj_b"]/1e6:8.2f} {d["dbg_base_b"]/1e6:8.2f} {d["dbg_compact_b"]/1e6:8.2f} {sv:5.1f}% '
              f'{d["max_tot_compact"]/1048576:8.2f} {d["m5_eh_delta_b"]/1024:8.1f}')

    print('\n=== 6. INLINE STRINGS vs UNIQUE STRINGS & HUGEPAGE SLACK ===')
    hdr6 = f'{"corpus":10s} {"inl_KB":>8s} {"uniq_n":>7s} {"uniq_KB":>8s} {"strx_KB":>8s} {"hot_KB":>7s} {"wrk_KB":>7s} {"dns_KB":>7s} {"slb_KB":>7s} {"rss_KB":>8s} {"huge_KB":>8s} {"minflt":>7s}'
    print(hdr6)
    for c, d in data.items():
        strx_kb = (d['uniq_name_b'] + d['uniq_names'] * 28) / 1024.0
        print(f'{c:10s} {d["inline_name_b"]/1024:8.1f} {d["uniq_names"]:7d} {d["uniq_name_b"]/1024:8.1f} {strx_kb:8.1f} '
              f'{d["hot_slab_b"]/1024:7.0f} {d["work_slab_b"]/1024:7.0f} {d["dense_slab_b"]/1024:7.0f} {d["slab_b"]/1024:7.0f} '
              f'{d["rss_kb"]:8d} {d["huge_kb"]:8d} {d["minflt"]:7d}')


if __name__ == '__main__':
    main()
