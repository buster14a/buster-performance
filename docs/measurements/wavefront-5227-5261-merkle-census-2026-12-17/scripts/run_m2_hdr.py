#!/usr/bin/env python3
"""Measurement 2B + 2C: Real shared-header edit invalidation simulations across all 6 corpora
plus GPT-6 8-mutation ABI/semantic soundness suite on benchpress (CPU 2, exclusive.sh per corpus)."""
import csv, os, shutil, subprocess, sys, tempfile

DIR = os.path.expanduser("~/buster-fast-bench/census-5227-5261")
BIN_CENSUS = f"{DIR}/bin/buster-wf-census"
BIN_STOCK = f"{DIR}/bin/buster-wf-cc-stock"
CORP = "/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
RAD = os.path.expanduser("~/buster-fast-bench/census-5227-5261/corpora/rad/raddebugger")
HDR = os.path.expanduser("~/buster-fast-bench/census-5227-5261/corpora/rad/headers")
LUA_DIR = os.path.expanduser("~/buster-fast-bench/census-5227-5261/corpora/lua-5.4.8/src")
LUA_LIST = [l.strip() for l in open(os.path.expanduser("~/buster-fast-bench/census-5227-5261/corpora/lua33.list")) if l.strip()]
MUSL_LIST = [l.strip() for l in open(os.path.expanduser("~/buster-fast-bench/census-5227-5261/corpora/musl1336.list")) if l.strip()]
WORK = "/dev/shm/census5227_m2"

def load_baseline(corpus):
    with open(f"{DIR}/out/m1_{corpus}_census.tsv") as f:
        mc = list(csv.DictReader(f, delimiter="\t"))
    with open(f"{DIR}/out/m1_{corpus}_time.tsv") as f:
        mt = list(csv.DictReader(f, delimiter="\t"))
    if len(mt) != len(mc):
        by_tu_t, by_tu_c = {}, {}
        for r in mt: by_tu_t.setdefault(r["tu_idx"], []).append(r)
        for r in mc: by_tu_c.setdefault(r["tu_idx"], []).append(r)
        aligned = []
        for tu, crows in by_tu_c.items():
            trows = by_tu_t[tu]
            if len(trows) > len(crows):
                trows = trows[len(trows) - len(crows):]
            aligned.extend(trows)
        mt = aligned
    assert len(mc) == len(mt)
    # Key each function by (tu_base, fn_name, occurrence_idx_within_tu)
    occ = {}
    base = {}
    tot_cyc = 0.0
    for i, r in enumerate(mc):
        k0 = (r["tu_base"], r["fn_name"])
        idx = occ.get(k0, 0)
        occ[k0] = idx + 1
        key = (r["tu_base"], r["fn_name"], idx)
        cyc = float(mt[i]["total_fb_enc_cyc"])
        tot_cyc += cyc
        base[key] = (r["h_merkle_whole"], r["h_merkle_field"], r["h_body"], cyc, int(r["taint_flags"], 16))
    return base, len(mc), tot_cyc

def run_census_cmd(corpus_label, tsv_out, args):
    cmd = ["taskset", "-c", "2", BIN_CENSUS, "--merkle-census", corpus_label, "none", tsv_out, "none", "none"] + args
    p = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    if p.returncode != 0:
        raise RuntimeError(f"census failed ({corpus_label}): rc={p.returncode}\nSTDOUT:\n{p.stdout}\nSTDERR:\n{p.stderr}")

def rebaseline_from_tsv(base, work_tsv):
    """Refresh baseline Merkle hashes from an unedited compile at the exact work directory path
    so __FILE__ paths match identically, while keeping calibrated cycles and taint flags from M1."""
    with open(work_tsv) as f:
        ed = list(csv.DictReader(f, delimiter="\t"))
    assert len(ed) == len(base), f"rebaseline count mismatch: {len(ed)} != {len(base)}"
    occ = {}
    out = {}
    for r in ed:
        k0 = (r["tu_base"], r["fn_name"])
        idx = occ.get(k0, 0)
        occ[k0] = idx + 1
        key = (r["tu_base"], r["fn_name"], idx)
        _, _, _, cyc, tf = base[key]
        out[key] = (r["h_merkle_whole"], r["h_merkle_field"], r["h_body"], cyc, tf)
    return out

def compare_against_base(base, tot_fns, tot_cyc, edited_tsv):
    with open(edited_tsv) as f:
        ed = list(csv.DictReader(f, delimiter="\t"))
    occ = {}
    ed_map = {}
    for r in ed:
        k0 = (r["tu_base"], r["fn_name"])
        idx = occ.get(k0, 0)
        occ[k0] = idx + 1
        ed_map[(r["tu_base"], r["fn_name"], idx)] = (r["h_merkle_whole"], r["h_merkle_field"], r["h_body"])

    same_w_fn = 0; same_w_cyc = 0.0
    same_f_fn = 0; same_f_cyc = 0.0
    same_b_fn = 0; same_b_cyc = 0.0
    changed_samples = []
    for key, (bw, bf, bb, cyc, tf) in base.items():
        ev = ed_map.get(key)
        if ev is None:
            if len(changed_samples) < 5: changed_samples.append(f"{key[1]}(missing)")
            continue
        if ev[0] == bw:
            same_w_fn += 1; same_w_cyc += cyc
        else:
            if len(changed_samples) < 5: changed_samples.append(f"{key[1]}(tf=0x{tf:x})")
        if ev[1] == bf:
            same_f_fn += 1; same_f_cyc += cyc
        if ev[2] == bb:
            same_b_fn += 1; same_b_cyc += cyc
    return {
        "ed_fns": len(ed),
        "tot_fns": tot_fns,
        "tot_cyc": tot_cyc,
        "whole_fn": same_w_fn, "whole_fn_pct": 100.0 * same_w_fn / tot_fns,
        "whole_cyc_pct": 100.0 * same_w_cyc / tot_cyc,
        "field_fn": same_f_fn, "field_fn_pct": 100.0 * same_f_fn / tot_fns,
        "field_cyc_pct": 100.0 * same_f_cyc / tot_cyc,
        "body_fn": same_b_fn, "body_fn_pct": 100.0 * same_b_fn / tot_fns,
        "body_cyc_pct": 100.0 * same_b_cyc / tot_cyc,
        "changed_samples": changed_samples,
    }

def replace_once(text, old, new, desc):
    c = text.count(old)
    if c != 1:
        raise RuntimeError(f"replace_once [{desc}]: expected 1 match, got {c}")
    return text.replace(old, new, 1)

def run_sqlite3(results):
    base, n, tot_cyc = load_baseline("sqlite3")
    src = open(f"{CORP}/sqlite/sqlite3.c", "r").read()
    os.makedirs(f"{WORK}/sqlite3", exist_ok=True)
    flags = ["-O0", "-c", "-DSQLITE_THREADSAFE=0", "-DSQLITE_OMIT_LOAD_EXTENSION"]

    anchor_hdr_comment = "/*\n** A macro to discover the encoding of a database.\n*/"
    anchor_struct_end = "  sqlite3 *pNextBlocked;        /* Next in list of all blocked connections */\n#endif\n};"
    anchor_dbfree = "SQLITE_PRIVATE void sqlite3DbFree(sqlite3 *db, void *p){\n"
    anchor_getvarint = "#define getVarint32(A,B)  \\\n  (u8)((*(A)<(u8)0x80)?((B)=(u32)*(A)),1:sqlite3GetVarint32((A),(u32 *)&(B)))"

    scenarios = [
        ("hdr_a_proto_noshift",
         replace_once(src, anchor_hdr_comment,
                      "/* proto */\nSQLITE_PRIVATE int wf_census_unused_proto_5227(int a, const char *b);\n/* end */", "a_noshift")),
        ("hdr_a_proto_plus1line",
         replace_once(src, anchor_hdr_comment,
                      "SQLITE_PRIVATE int wf_census_unused_proto_5227(int a, const char *b);\n" + anchor_hdr_comment, "a_p1")),
        ("hdr_b_def_enum_noshift",
         replace_once(src, anchor_hdr_comment,
                      "#define WF_CENSUS_UNUSED_MACRO_5227 0x5227\nenum { WF_CENSUS_UNUSED_ENUM_5227 = 5227 };\n/* end */", "b_noshift")),
        ("hdr_b_def_enum_plus1line",
         replace_once(src, anchor_hdr_comment,
                      "#define WF_CENSUS_UNUSED_MACRO_5227 0x5227\nenum { WF_CENSUS_UNUSED_ENUM_5227 = 5227 };\n" + anchor_hdr_comment, "b_p1")),
        ("hdr_c_struct_sqlite3",
         replace_once(src,
                      "  ** When X.pBlockingConnection==Y, that means that something that X tried\n"
                      "  ** tried to do recently failed with an SQLITE_LOCKED error due to locks\n"
                      "  ** held by Y.\n"
                      "  */\n"
                      "  sqlite3 *pBlockingConnection; /* Connection that caused SQLITE_LOCKED */\n"
                      "  sqlite3 *pUnlockConnection;           /* Connection to watch for unlock */\n"
                      "  void *pUnlockArg;                     /* Argument to xUnlockNotify */\n"
                      "  void (*xUnlockNotify)(void **, int);  /* Unlock notify callback */\n"
                      "  sqlite3 *pNextBlocked;        /* Next in list of all blocked connections */\n"
                      "#endif\n"
                      "};",
                      "  ** When X.pBlockingConnection==Y, that means that something that X tried\n"
                      "  ** tried to do recently failed with an SQLITE_LOCKED error due to locks\n"
                      "  ** held by Y. */\n"
                      "  sqlite3 *pBlockingConnection; /* Connection that caused SQLITE_LOCKED */\n"
                      "  sqlite3 *pUnlockConnection;           /* Connection to watch for unlock */\n"
                      "  void *pUnlockArg;                     /* Argument to xUnlockNotify */\n"
                      "  void (*xUnlockNotify)(void **, int);  /* Unlock notify callback */\n"
                      "  sqlite3 *pNextBlocked;        /* Next in list of all blocked connections */\n"
                      "#endif\n"
                      "  int wf_census_pad_5227;\n"
                      "};", "c_sqlite3")),
        ("hdr_d1_inline_helper_body_sqlite3DbFree",
         replace_once(src, anchor_dbfree, "SQLITE_PRIVATE void sqlite3DbFree(sqlite3 *db, void *p){ (void)0;\n", "d1_dbfree")),
        ("hdr_d2_macro_helper_getVarint32",
         replace_once(src, anchor_getvarint,
                      "#define getVarint32(A,B)  \\\n  ((void)0,(u8)((*(A)<(u8)0x80)?((B)=(u32)*(A)),1:sqlite3GetVarint32((A),(u32 *)&(B))))", "d2_varint")),
    ]
    ep = f"{WORK}/sqlite3/sqlite3.c"
    open(ep, "w").write(src)
    base_tsv = f"{WORK}/sqlite3/base_unedited.tsv"
    run_census_cmd("sqlite3", base_tsv, flags + [ep])
    base = rebaseline_from_tsv(base, base_tsv)

    for sname, content in scenarios:
        open(ep, "w").write(content)
        tsv = f"{WORK}/sqlite3/{sname}.tsv"
        run_census_cmd("sqlite3", tsv, flags + [ep])
        res = compare_against_base(base, n, tot_cyc, tsv)
        results.append(("sqlite3", sname, res))
        extra = f" changed={','.join(res['changed_samples'])}" if res["changed_samples"] else ""
        print(f"[sqlite3] {sname:40s} whole={res['whole_fn_pct']:6.2f}%fn / {res['whole_cyc_pct']:6.2f}%cyc | field={res['field_fn_pct']:6.2f}%fn / {res['field_cyc_pct']:6.2f}%cyc | body={res['body_cyc_pct']:6.2f}%cyc{extra}", flush=True)

def run_rad(corpus, rel_unit, objname, results):
    base, n, tot_cyc = load_baseline(corpus)
    work_rad = f"{WORK}/rad_{corpus}"
    if os.path.exists(work_rad): shutil.rmtree(work_rad)
    shutil.copytree(f"{RAD}/src", f"{work_rad}/src")
    if os.path.exists(f"{RAD}/local"):
        shutil.copytree(f"{RAD}/local", f"{work_rad}/local")
    else:
        os.makedirs(f"{work_rad}/local", exist_ok=True)
    flags = [
        "-c", "-w", "-O0", "-g", "-mcx16", "-DBUILD_DEBUG=1", "-D_GNU_SOURCE", "-D_USE_MATH_DEFINES",
        "-Dstrdup=_strdup", "-Dgnu_printf=printf", "-DLNX_WM_ICON=1",
        '-DBUILD_GIT_HASH="5b0d5f6"', "-DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103",
        "-nostdinc", f"-I{work_rad}/src", f"-I{work_rad}/local",
        f"-I{HDR}/gui/freetype2", f"-I{HDR}/gui/libpng16",
        "-isystem", f"{HDR}/gui", "-isystem", f"{HDR}/clang", "-isystem", f"{HDR}/system",
        f"{work_rad}/src/{rel_unit}",
    ]
    base_tsv = f"{work_rad}/base_unedited.tsv"
    run_census_cmd(objname, base_tsv, flags)
    base = rebaseline_from_tsv(base, base_tsv)

    bsh = f"{work_rad}/src/base/base_strings.h"
    bah = f"{work_rad}/src/base/base_arena.h"
    bac = f"{work_rad}/src/base/base_arena.c"
    orig_bsh = open(bsh, "r").read()
    orig_bah = open(bah, "r").read()
    orig_bac = open(bac, "r").read()

    scenarios = [
        ("hdr_a_proto", bsh, orig_bsh,
         replace_once(orig_bsh, "#endif // BASE_STRINGS_H", "internal int wf_census_unused_proto_5227(int a, const char *b);\n#endif // BASE_STRINGS_H", "rad_a")),
        ("hdr_b_def_enum", bsh, orig_bsh,
         replace_once(orig_bsh, "#endif // BASE_STRINGS_H", "#define WF_CENSUS_UNUSED_MACRO_5227 0x5227\nenum { WF_CENSUS_UNUSED_ENUM_5227 = 5227 };\n#endif // BASE_STRINGS_H", "rad_b")),
        ("hdr_c1_struct_String8", bsh, orig_bsh,
         replace_once(orig_bsh, "struct String8\n{\n  U8 *str;\n  U64 size;\n};",
                      "struct String8\n{\n  U8 *str;\n  U64 size;\n  U64 wf_census_pad_5227;\n};", "rad_c1")),
        ("hdr_c2_struct_Arena", bah, orig_bah,
         replace_once(orig_bah, "#endif\n};\nStaticAssert(sizeof(Arena) <= ARENA_HEADER_SIZE",
                      "#endif\n  U64 wf_census_pad_5227;\n};\nStaticAssert(sizeof(Arena) <= ARENA_HEADER_SIZE", "rad_c2")),
        ("hdr_d1_inline_helper_body_arena_push", bac, orig_bac,
         replace_once(orig_bac, "arena_push(Arena *arena, U64 size, U64 align, B32 zero)\n{",
                      "arena_push(Arena *arena, U64 size, U64 align, B32 zero)\n{ (void)0;", "rad_d1")),
        ("hdr_d2_macro_helper_str8_lit", bsh, orig_bsh,
         replace_once(orig_bsh, "#define str8_lit(S)  str8((U8*)(S), sizeof(S) - 1)",
                      "#define str8_lit(S)  str8((U8*)(S), (sizeof(S) - 1) + 0)", "rad_d2")),
    ]
    for sname, fpath, orig_txt, new_txt in scenarios:
        open(fpath, "w").write(new_txt)
        tsv = f"{work_rad}/{sname}.tsv"
        try:
            run_census_cmd(objname, tsv, flags)
            res = compare_against_base(base, n, tot_cyc, tsv)
            results.append((corpus, sname, res))
            extra = f" changed={','.join(res['changed_samples'])}" if res["changed_samples"] else ""
            print(f"[{corpus}] {sname:40s} whole={res['whole_fn_pct']:6.2f}%fn / {res['whole_cyc_pct']:6.2f}%cyc | field={res['field_fn_pct']:6.2f}%fn / {res['field_cyc_pct']:6.2f}%cyc | body={res['body_cyc_pct']:6.2f}%cyc{extra}", flush=True)
        finally:
            open(fpath, "w").write(orig_txt)
    shutil.rmtree(work_rad)

def run_lua(results):
    base, n, tot_cyc = load_baseline("lua")
    work_lua = f"{WORK}/lua"
    if os.path.exists(work_lua): shutil.rmtree(work_lua)
    shutil.copytree(LUA_DIR, work_lua)
    files = [f"{work_lua}/{os.path.basename(p)}" for p in LUA_LIST]
    flags = ["-w", "-std=gnu99", "-DLUA_COMPAT_5_3", "-DLUA_USE_LINUX", "-c"] + files

    base_tsv = f"{work_lua}/base_unedited.tsv"
    run_census_cmd("lua", base_tsv, flags)
    base = rebaseline_from_tsv(base, base_tsv)

    luah = f"{work_lua}/lua.h"
    lstateh = f"{work_lua}/lstate.h"
    lobjh = f"{work_lua}/lobject.h"
    lapic = f"{work_lua}/lapi.c"
    o_luah = open(luah).read()
    o_lstateh = open(lstateh).read()
    o_lobjh = open(lobjh).read()
    o_lapic = open(lapic).read()

    # Insert right before final #endif of lua.h
    idx_end = o_luah.rfind("#endif")
    luah_a = o_luah[:idx_end] + "extern int wf_census_unused_proto_5227(int a, const char *b);\n" + o_luah[idx_end:]
    luah_b = o_luah[:idx_end] + "#define WF_CENSUS_UNUSED_MACRO_5227 0x5227\nenum { WF_CENSUS_UNUSED_ENUM_5227 = 5227 };\n" + o_luah[idx_end:]

    scenarios = [
        ("hdr_a_proto", luah, o_luah, luah_a),
        ("hdr_b_def_enum", luah, o_luah, luah_b),
        ("hdr_c_struct_lua_State", lstateh, o_lstateh,
         replace_once(o_lstateh, "  volatile l_signalT hookmask;\n};", "  volatile l_signalT hookmask;\n  int wf_census_pad_5227;\n};", "lua_c")),
        ("hdr_d1_inline_helper_body_index2value", lapic, o_lapic,
         replace_once(o_lapic, "static TValue *index2value (lua_State *L, int idx) {", "static TValue *index2value (lua_State *L, int idx) { (void)0;", "lua_d1")),
        ("hdr_d2_macro_helper_rawtt", lobjh, o_lobjh,
         replace_once(o_lobjh, "#define rawtt(o)\t((o)->tt_)", "#define rawtt(o)\t((o)->tt_ + 0)", "lua_d2")),
    ]
    for sname, fpath, orig_txt, new_txt in scenarios:
        open(fpath, "w").write(new_txt)
        tsv = f"{work_lua}/{sname}.tsv"
        try:
            run_census_cmd("lua", tsv, flags)
            res = compare_against_base(base, n, tot_cyc, tsv)
            results.append(("lua", sname, res))
            extra = f" changed={','.join(res['changed_samples'])}" if res["changed_samples"] else ""
            print(f"[lua] {sname:40s} whole={res['whole_fn_pct']:6.2f}%fn / {res['whole_cyc_pct']:6.2f}%cyc | field={res['field_fn_pct']:6.2f}%fn / {res['field_cyc_pct']:6.2f}%cyc | body={res['body_cyc_pct']:6.2f}%cyc{extra}", flush=True)
        finally:
            open(fpath, "w").write(orig_txt)
    shutil.rmtree(work_lua)

def run_musl(results):
    base, n, tot_cyc = load_baseline("musl")
    work_musl = f"{WORK}/musl"
    if os.path.exists(work_musl): shutil.rmtree(work_musl)
    shutil.copytree(f"{CORP}/libc/musl", f"{work_musl}/musl")
    orig_prefix = f"{CORP}/libc/musl"
    work_prefix = f"{work_musl}/musl"
    work_files = [p.replace(orig_prefix, work_prefix, 1) for p in MUSL_LIST]

    base_flags = [
        "-w", "-std=c99", "-nostdinc", "-ffreestanding", "-D_XOPEN_SOURCE=700",
        f"-I{work_prefix}/arch/x86_64", f"-I{work_prefix}/arch/generic",
        f"-I{CORP}/musl-generated/obj/src/internal", f"-I{work_prefix}/src/include",
        f"-I{work_prefix}/src/internal", f"-I{CORP}/musl-generated/obj/include",
        f"-I{work_prefix}/include", "-c",
    ] + work_files

    base_tsv = f"{work_musl}/base_unedited.tsv"
    run_census_cmd("musl", base_tsv, base_flags)
    base = rebaseline_from_tsv(base, base_tsv)

    p_stdio = f"{work_prefix}/include/stdio.h"
    p_stdio_impl = f"{work_prefix}/src/internal/stdio_impl.h"
    p_sysc = f"{work_prefix}/arch/x86_64/syscall_arch.h"
    p_lock = f"{work_prefix}/src/internal/lock.h"

    o_stdio = open(p_stdio).read()
    idx_end = o_stdio.rfind("#endif")
    stdio_a = o_stdio[:idx_end] + "extern int wf_census_unused_proto_5227(int a, const char *b);\n" + o_stdio[idx_end:]
    stdio_b = o_stdio[:idx_end] + "#define WF_CENSUS_UNUSED_MACRO_5227 0x5227\nenum { WF_CENSUS_UNUSED_ENUM_5227 = 5227 };\n" + o_stdio[idx_end:]

    o_stdio_impl = open(p_stdio_impl).read()
    stdio_impl_c = replace_once(o_stdio_impl, "\tstruct __locale_struct *locale;\n};",
                                "\tstruct __locale_struct *locale;\n\tint wf_census_pad_5227;\n};", "musl_c")

    o_sysc = open(p_sysc).read()
    sysc_d1 = replace_once(o_sysc, "static __inline long __syscall3(long n, long a1, long a2, long a3)\n{",
                           "static __inline long __syscall3(long n, long a1, long a2, long a3)\n{ (void)0;", "musl_d1")

    o_lock = open(p_lock).read()
    lock_d2 = replace_once(o_lock, "#define LOCK(x) __lock(x)", "#define LOCK(x) ((void)0, __lock(x))", "musl_d2")

    scenarios = [
        ("hdr_a_proto", p_stdio, o_stdio, stdio_a),
        ("hdr_b_def_enum", p_stdio, o_stdio, stdio_b),
        ("hdr_c_struct_FILE", p_stdio_impl, o_stdio_impl, stdio_impl_c),
        ("hdr_d1_inline_helper_body_syscall3", p_sysc, o_sysc, sysc_d1),
        ("hdr_d2_macro_helper_LOCK", p_lock, o_lock, lock_d2),
    ]
    for sname, fpath, orig_txt, new_txt in scenarios:
        open(fpath, "w").write(new_txt)
        tsv = f"{work_musl}/{sname}.tsv"
        try:
            run_census_cmd("musl", tsv, base_flags)
            res = compare_against_base(base, n, tot_cyc, tsv)
            results.append(("musl", sname, res))
            extra = f" changed={','.join(res['changed_samples'])}" if res["changed_samples"] else ""
            print(f"[musl] {sname:40s} whole={res['whole_fn_pct']:6.2f}%fn / {res['whole_cyc_pct']:6.2f}%cyc | field={res['field_fn_pct']:6.2f}%fn / {res['field_cyc_pct']:6.2f}%cyc | body={res['body_cyc_pct']:6.2f}%cyc{extra}", flush=True)
        finally:
            open(fpath, "w").write(orig_txt)
    shutil.rmtree(work_musl)

def run_soundness_suite():
    print("\n=== PART 2C: GPT-6 8-MUTATION ABI & SEMANTIC SOUNDNESS SUITE ===", flush=True)
    sdir = f"{WORK}/soundness"
    if os.path.exists(sdir): shutil.rmtree(sdir)
    os.makedirs(sdir, exist_ok=True)
    base_src = r'''
typedef int MySignedT;
enum MyEnum { E_VAL = 10 };
struct OffS { int a; int b; };
struct AbiPair { int x; int y; };
struct BfS { unsigned int a : 3; unsigned int b : 5; unsigned int c : 24; };
#pragma pack(push, 8)
struct PackS { char a; int b; };
#pragma pack(pop)
extern int ext_callee(int x);

int fn_control(int v) { return v * 3 + 7; }
int fn_offset(struct OffS *p) { return p->b; }
int fn_abi(struct AbiPair p) { return (int)p.x + (int)p.y; }
unsigned int fn_bf(struct BfS *p) { return p->a + p->b; }
int fn_typedef(MySignedT x) { return x < 0 ? 1 : 0; }
int fn_enum(int x) { return x + E_VAL; }
int fn_callee(int x) { return ext_callee(x); }
int fn_pack(struct PackS *p) { return p->b; }
const char *fn_str(void) { return "hello_base"; }
'''
    mutations = [
        ("m1_struct_offset", "struct OffS { int a; int b; };", "struct OffS { int a; int pad; int b; };", "fn_offset"),
        ("m2_abi_int_to_float_same_sizeof", "struct AbiPair { int x; int y; };", "struct AbiPair { float x; int y; };", "fn_abi"),
        ("m3_bitfield_same_sizeof", "struct BfS { unsigned int a : 3; unsigned int b : 5; unsigned int c : 24; };", "struct BfS { unsigned int a : 4; unsigned int b : 4; unsigned int c : 24; };", "fn_bf"),
        ("m4_typedef_signedness", "typedef int MySignedT;", "typedef unsigned int MySignedT;", "fn_typedef"),
        ("m5_enum_value", "enum MyEnum { E_VAL = 10 };", "enum MyEnum { E_VAL = 42 };", "fn_enum"),
        ("m6_callee_variadic", "extern int ext_callee(int x);", "extern int ext_callee(int x, ...);", "fn_callee"),
        ("m7_pragma_pack", "#pragma pack(push, 8)", "#pragma pack(push, 1)", "fn_pack"),
        ("m8_string_literal", '"hello_base"', '"hello_edit"', "fn_str"),
    ]
    def compile_one(tag, code):
        cpath = f"{sdir}/{tag}.c"
        tsv = f"{sdir}/{tag}.tsv"
        oc = f"{sdir}/{tag}_census"
        os.makedirs(oc, exist_ok=True)
        open(cpath, "w").write(code)
        subprocess.run(["taskset", "-c", "2", BIN_CENSUS, "--merkle-census", tag, oc, tsv, "none", "none", "-c", cpath], check=True, stdout=subprocess.PIPE)
        os_path = f"{sdir}/{tag}_stock.o"
        subprocess.run(["taskset", "-c", "2", BIN_STOCK, "-c", cpath, "-o", os_path], check=True)
        assert open(f"{oc}/{tag}.o", "rb").read() == open(os_path, "rb").read(), f"parity fail on {tag}"
        with open(tsv) as f:
            return {r["fn_name"]: (r["h_merkle_whole"], r["h_merkle_field"]) for r in csv.DictReader(f, delimiter="\t")}

    bmap = compile_one("base", base_src)
    all_pass = True
    for mname, old, new, target_fn in mutations:
        mmap = compile_one(mname, replace_once(base_src, old, new, mname))
        target_miss_w = (mmap[target_fn][0] != bmap[target_fn][0])
        target_miss_f = (mmap[target_fn][1] != bmap[target_fn][1])
        ctrl_hit_w = (mmap["fn_control"][0] == bmap["fn_control"][0])
        ctrl_hit_f = (mmap["fn_control"][1] == bmap["fn_control"][1])
        ok = target_miss_w and target_miss_f and ctrl_hit_w and ctrl_hit_f
        all_pass = all_pass and ok
        print(f"  {mname:34s} target={target_fn:11s} miss(whole={target_miss_w},field={target_miss_f}) ctrl_hit=({ctrl_hit_w},{ctrl_hit_f}) o_parity=PASS -> {'PASS' if ok else 'FAIL'}")
    shutil.rmtree(sdir)
    assert all_pass, "soundness suite failed!"
    print("SOUNDNESS SUITE: 8/8 PASS (100% miss on mutated target, 100% hit on control, 100% .o parity)")

if __name__ == "__main__":
    target = sys.argv[1]
    out_tsv = sys.argv[2]
    results = []
    if target == "sqlite3": run_sqlite3(results)
    elif target == "raddbg": run_rad("raddbg", "raddbg/raddbg_main.c", "raddbg_main", results)
    elif target == "radbin": run_rad("radbin", "radbin/radbin_main.c", "radbin_main", results)
    elif target == "lnk": run_rad("lnk", "linker/lnk.c", "lnk", results)
    elif target == "lua": run_lua(results)
    elif target == "musl": run_musl(results)
    elif target == "soundness": run_soundness_suite(); sys.exit(0)
    else: raise RuntimeError(f"unknown target {target}")
    exists = os.path.exists(out_tsv)
    with open(out_tsv, "a" if exists else "w", newline="") as f:
        w = csv.writer(f, delimiter="\t")
        if not exists:
            w.writerow(["corpus", "scenario", "tot_fns", "ed_fns", "whole_fn", "whole_fn_pct", "whole_cyc_pct",
                        "field_fn", "field_fn_pct", "field_cyc_pct", "body_fn", "body_fn_pct", "body_cyc_pct"])
        for corp, sc, r in results:
            w.writerow([corp, sc, r["tot_fns"], r["ed_fns"], r["whole_fn"], f"{r['whole_fn_pct']:.2f}", f"{r['whole_cyc_pct']:.2f}",
                        r["field_fn"], f"{r['field_fn_pct']:.2f}", f"{r['field_cyc_pct']:.2f}",
                        r["body_fn"], f"{r['body_fn_pct']:.2f}", f"{r['body_cyc_pct']:.2f}"])
