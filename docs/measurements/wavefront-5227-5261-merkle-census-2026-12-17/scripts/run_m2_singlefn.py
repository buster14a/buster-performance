#!/usr/bin/env python3
"""Measurement 2A: Real single-function body edit simulation across 50 sampled functions per corpus
(both same-line edit and +1-line shift edit), compiled through real buster-wf-census on CPU 2."""
import csv, os, re, shutil, statistics, subprocess, sys

DIR = os.path.expanduser("~/buster-fast-bench/census-5227-5261")
BIN_CENSUS = f"{DIR}/bin/buster-wf-census"
CORP = "/var/lib/buster-9700x/corpora/preprocessor-391e729af658"
RAD = os.path.expanduser("~/buster-fast-bench/census-5227-5261/corpora/rad/raddebugger")
HDR = os.path.expanduser("~/buster-fast-bench/census-5227-5261/corpora/rad/headers")
LUA_DIR = os.path.expanduser("~/buster-fast-bench/census-5227-5261/corpora/lua-5.4.8/src")
LUA_LIST = [l.strip() for l in open(os.path.expanduser("~/buster-fast-bench/census-5227-5261/corpora/lua33.list")) if l.strip()]
MUSL_LIST = [l.strip() for l in open(os.path.expanduser("~/buster-fast-bench/census-5227-5261/corpora/musl1336.list")) if l.strip()]
WORK = "/dev/shm/census5227_m2_1fn"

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
    occ = {}
    rows = []
    base = {}
    tot_cyc = 0.0
    for i, r in enumerate(mc):
        k0 = (r["tu_base"], r["fn_name"])
        idx = occ.get(k0, 0)
        occ[k0] = idx + 1
        key = (r["tu_base"], r["fn_name"], idx)
        cyc = float(mt[i]["total_fb_enc_cyc"])
        tot_cyc += cyc
        base[key] = (r["h_merkle_whole"], r["h_merkle_field"], cyc, int(r["taint_flags"], 16))
        rows.append((i, key, r["tu_idx"], r["tu_base"], r["fn_name"], int(r["body_toks"]), cyc, int(r["taint_flags"], 16)))
    return rows, base, len(mc), tot_cyc

def find_fn_open_braces(text, fn_name):
    """Locate all candidate opening '{' offsets of a C function definition named fn_name."""
    out = []
    pat = re.compile(r'(?<![A-Za-z0-9_])' + re.escape(fn_name) + r'\s*\(')
    for m in pat.finditer(text):
        line_start = text.rfind('\n', 0, m.start()) + 1
        prefix = text[line_start:m.start()].strip()
        if any(tok in prefix for tok in ('return', 'if', 'while', 'for', 'switch', '=', ';', '(', '->', '.', '#')):
            continue
        if prefix.startswith('//') or prefix.startswith('*'):
            continue
        pos = m.end() - 1
        depth = 0
        n = len(text)
        while pos < n:
            ch = text[pos]
            if ch == '(': depth += 1
            elif ch == ')':
                depth -= 1
                if depth == 0:
                    pos += 1
                    break
            pos += 1
        if depth != 0:
            continue
        while pos < n and text[pos] in ' \t\r\n':
            pos += 1
        if pos < n and text[pos] == '{':
            out.append(pos)
    return out

def run_census(corpus_label, tsv_out, args):
    cmd = ["taskset", "-c", "2", BIN_CENSUS, "--merkle-census", corpus_label, "none", tsv_out, "none", "none"] + args
    p = subprocess.run(cmd, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    if p.returncode != 0:
        return False, p.stderr[:300]
    return True, ""

def diff_census(base, tot_fns, tot_cyc, edited_tsv, tu_subset_base=None):
    with open(edited_tsv) as f:
        ed = list(csv.DictReader(f, delimiter="\t"))
    occ = {}
    ed_map = {}
    for r in ed:
        k0 = (r["tu_base"], r["fn_name"])
        idx = occ.get(k0, 0)
        occ[k0] = idx + 1
        ed_map[(r["tu_base"], r["fn_name"], idx)] = (r["h_merkle_whole"], r["h_merkle_field"])

    if tu_subset_base is not None:
        # Multi-TU (musl): only one TU was recompiled; untouched TUs retain 100% identical hashes.
        lost_fn = 0; lost_cyc = 0.0
        lost_f_fn = 0; lost_f_cyc = 0.0
        for key in tu_subset_base:
            bw, bf, cyc, tf = base[key]
            ev = ed_map.get(key)
            if ev is None or ev[0] != bw:
                lost_fn += 1; lost_cyc += cyc
            if ev is None or ev[1] != bf:
                lost_f_fn += 1; lost_f_cyc += cyc
        return (tot_fns - lost_fn, 100.0 * (tot_fns - lost_fn) / tot_fns, 100.0 * (tot_cyc - lost_cyc) / tot_cyc,
                tot_fns - lost_f_fn, 100.0 * (tot_fns - lost_f_fn) / tot_fns, 100.0 * (tot_cyc - lost_f_cyc) / tot_cyc)

    same_w_fn = 0; same_w_cyc = 0.0
    same_f_fn = 0; same_f_cyc = 0.0
    for key, (bw, bf, cyc, tf) in base.items():
        ev = ed_map.get(key)
        if ev is not None:
            if ev[0] == bw: same_w_fn += 1; same_w_cyc += cyc
            if ev[1] == bf: same_f_fn += 1; same_f_cyc += cyc
    return (same_w_fn, 100.0 * same_w_fn / tot_fns, 100.0 * same_w_cyc / tot_cyc,
            same_f_fn, 100.0 * same_f_fn / tot_fns, 100.0 * same_f_cyc / tot_cyc)

def pct(vals, p):
    s = sorted(vals)
    idx = min(len(s) - 1, max(0, int(round((p / 100.0) * (len(s) - 1)))))
    return s[idx]

def run_corpus(corpus, raw_tsv, summary_tsv):
    rows, base, tot_fns, tot_cyc = load_baseline(corpus)
    work_c = f"{WORK}/{corpus}"
    if os.path.exists(work_c): shutil.rmtree(work_c)
    os.makedirs(work_c, exist_ok=True)

    # Prepare editable source tree & file finder
    src_files = {}  # path -> text
    if corpus == "sqlite3":
        ep = f"{work_c}/sqlite3.c"
        shutil.copy2(f"{CORP}/sqlite/sqlite3.c", ep)
        src_files[ep] = open(ep).read()
        flags = ["-O0", "-c", "-DSQLITE_THREADSAFE=0", "-DSQLITE_OMIT_LOAD_EXTENSION", ep]
        objname = "sqlite3"
    elif corpus in ("raddbg", "radbin", "lnk"):
        shutil.copytree(f"{RAD}/src", f"{work_c}/src")
        if os.path.exists(f"{RAD}/local"): shutil.copytree(f"{RAD}/local", f"{work_c}/local")
        else: os.makedirs(f"{work_c}/local", exist_ok=True)
        rel = {"raddbg": "raddbg/raddbg_main.c", "radbin": "radbin/radbin_main.c", "lnk": "linker/lnk.c"}[corpus]
        objname = {"raddbg": "raddbg_main", "radbin": "radbin_main", "lnk": "lnk"}[corpus]
        flags = [
            "-c", "-w", "-O0", "-g", "-mcx16", "-DBUILD_DEBUG=1", "-D_GNU_SOURCE", "-D_USE_MATH_DEFINES",
            "-Dstrdup=_strdup", "-Dgnu_printf=printf", "-DLNX_WM_ICON=1",
            '-DBUILD_GIT_HASH="5b0d5f6"', "-DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103",
            "-nostdinc", f"-I{work_c}/src", f"-I{work_c}/local",
            f"-I{HDR}/gui/freetype2", f"-I{HDR}/gui/libpng16",
            "-isystem", f"{HDR}/gui", "-isystem", f"{HDR}/clang", "-isystem", f"{HDR}/system",
            f"{work_c}/src/{rel}",
        ]
        # Recursively collect #include "..." files reachable from unity root (skip win32/mac)
        inc_re = re.compile(r'^\s*#\s*include\s*"([^"]+)"', re.MULTILINE)
        stack = [f"{work_c}/src/{rel}"]
        seen = set()
        while stack:
            p = os.path.normpath(stack.pop())
            if p in seen or not os.path.isfile(p):
                continue
            if "/win32/" in p or "_win32." in p or "/mac/" in p:
                continue
            seen.add(p)
            txt = open(p, errors="replace").read()
            if p.endswith(".c") or p.endswith(".h"):
                src_files[p] = txt
            for m in inc_re.finditer(txt):
                inc = m.group(1)
                for base_dir in (os.path.dirname(p), f"{work_c}/src", f"{work_c}/local"):
                    cand = os.path.normpath(os.path.join(base_dir, inc))
                    if os.path.isfile(cand):
                        stack.append(cand)
                        break
    elif corpus == "lua":
        shutil.copytree(LUA_DIR, f"{work_c}/src")
        lua_work_files = [f"{work_c}/src/{os.path.basename(p)}" for p in LUA_LIST]
        for p in lua_work_files:
            src_files[p] = open(p).read()
        flags = ["-w", "-std=gnu99", "-DLUA_COMPAT_5_3", "-DLUA_USE_LINUX", "-c"] + lua_work_files
        objname = "lua"
    elif corpus == "musl":
        musl_flags_prefix = [
            "-w", "-std=c99", "-nostdinc", "-ffreestanding", "-D_XOPEN_SOURCE=700",
            f"-I{CORP}/libc/musl/arch/x86_64", f"-I{CORP}/libc/musl/arch/generic",
            f"-I{CORP}/musl-generated/obj/src/internal", f"-I{CORP}/libc/musl/src/include",
            f"-I{CORP}/libc/musl/src/internal", f"-I{CORP}/musl-generated/obj/include",
            f"-I{CORP}/libc/musl/include", "-c",
        ]
        objname = "musl"

    if corpus != "musl":
        # Compile unedited baseline at exact work_c path so __FILE__ macros match 100% identically
        base_tsv = f"{work_c}/base_unedited.tsv"
        ok, err = run_census(objname, base_tsv, flags)
        if not ok:
            raise RuntimeError(f"same-path baseline compile failed ({corpus}): {err}")
        with open(base_tsv) as f:
            ed = list(csv.DictReader(f, delimiter="\t"))
        assert len(ed) == len(base), f"same-path baseline fn count mismatch ({corpus}): {len(ed)} != {len(base)}"
        occ = {}
        new_base = {}
        for r in ed:
            k0 = (r["tu_base"], r["fn_name"])
            idx = occ.get(k0, 0)
            occ[k0] = idx + 1
            key = (r["tu_base"], r["fn_name"], idx)
            _, _, cyc, tf = base[key]
            new_base[key] = (r["h_merkle_whole"], r["h_merkle_field"], cyc, tf)
        base = new_base
        os.remove(base_tsv)

    # Pre-group keys per tu_base for musl single-TU fast recompile
    keys_by_tu = {}
    if corpus == "musl":
        for key in base:
            keys_by_tu.setdefault(key[0], []).append(key)

    def try_edit(s_idx, tu_base, fn_name, fpath, orig_txt, pos, mode, ins):
        new_txt = orig_txt[:pos + 1] + ins + orig_txt[pos + 1:]
        tsv = f"{work_c}/ed_{s_idx}_{mode}.tsv"
        if corpus == "musl":
            ep = f"{work_c}/{tu_base}"
            open(ep, "w").write(new_txt)
            orig_dir = os.path.dirname(fpath)
            ok, err = run_census("musl_1", tsv, [f"-I{orig_dir}"] + musl_flags_prefix + [ep])
            os.remove(ep)
            if not ok:
                return False, None, err
            res = diff_census(base, tot_fns, tot_cyc, tsv, tu_subset_base=keys_by_tu[tu_base])
        else:
            open(fpath, "w").write(new_txt)
            ok, err = run_census(objname, tsv, flags)
            open(fpath, "w").write(orig_txt)
            if not ok:
                return False, None, err
            res = diff_census(base, tot_fns, tot_cyc, tsv)
        os.remove(tsv)
        return True, res, ""

    def candidate_locs(row):
        fn_name = row[4]
        tu_base = row[3]
        tu_idx = int(row[2])
        locs = []
        if corpus == "musl":
            orig_path = MUSL_LIST[tu_idx]
            txt = open(orig_path, errors="replace").read()
            for pos in find_fn_open_braces(txt, fn_name):
                locs.append((orig_path, pos, txt))
        elif corpus == "lua":
            ep = f"{work_c}/src/{tu_base}"
            for pos in find_fn_open_braces(src_files[ep], fn_name):
                locs.append((ep, pos, src_files[ep]))
        elif corpus == "sqlite3":
            ep = f"{work_c}/sqlite3.c"
            for pos in find_fn_open_braces(src_files[ep], fn_name):
                locs.append((ep, pos, src_files[ep]))
        else:
            # Prefer .c files over .h files in RAD unity build
            for ep in sorted(src_files.keys(), key=lambda p: (0 if p.endswith(".c") else 1, p)):
                txt = src_files[ep]
                if fn_name in txt:
                    for pos in find_fn_open_braces(txt, fn_name):
                        locs.append((ep, pos, txt))
        return locs

    # Stratified sample of 50 active functions across 0..tot_fns-1 (auto-skipping inactive #if branches!)
    same_line_fn_pcts, same_line_cyc_pcts = [], []
    plus1_fn_pcts, plus1_cyc_pcts = [], []
    raw_records = []
    used_indices = set()
    for s_idx in range(50):
        target_i = int((s_idx + 0.5) * tot_fns / 50.0)
        done_slot = False
        for delta in range(0, min(120, tot_fns)):
            for cand_i in (target_i + delta, target_i - delta):
                if cand_i < 0 or cand_i >= tot_fns or cand_i in used_indices:
                    continue
                row = rows[cand_i]
                fn_name = row[4]
                tu_base = row[3]
                for fpath, pos, orig_txt in candidate_locs(row):
                    ok1, res1, err1 = try_edit(s_idx, tu_base, fn_name, fpath, orig_txt, pos, "sameline", " (void)0;")
                    if not ok1 or res1[0] >= tot_fns:
                        continue  # inactive #if branch or uneditable macro-expanded header
                    ok2, res2, err2 = try_edit(s_idx, tu_base, fn_name, fpath, orig_txt, pos, "plus1line", "\n(void)0;")
                    if not ok2 or res2[0] >= tot_fns:
                        raise RuntimeError(f"plus1line edit failed on active {corpus}:{fn_name}: {err2}")
                    used_indices.add(cand_i)
                    same_line_fn_pcts.append(res1[1]); same_line_cyc_pcts.append(res1[2])
                    plus1_fn_pcts.append(res2[1]); plus1_cyc_pcts.append(res2[2])
                    raw_records.append((corpus, s_idx, "sameline", cand_i, tu_base, fn_name, row[5], f"{row[6]:.1f}",
                                        res1[0], f"{res1[1]:.3f}", f"{res1[2]:.3f}", res1[3], f"{res1[4]:.3f}", f"{res1[5]:.3f}"))
                    raw_records.append((corpus, s_idx, "plus1line", cand_i, tu_base, fn_name, row[5], f"{row[6]:.1f}",
                                        res2[0], f"{res2[1]:.3f}", f"{res2[2]:.3f}", res2[3], f"{res2[4]:.3f}", f"{res2[5]:.3f}"))
                    done_slot = True
                    break
                if done_slot:
                    break
            if done_slot:
                break
        if not done_slot:
            raise RuntimeError(f"Could not locate active editable function near slot {s_idx} ({target_i}) in {corpus}")

    shutil.rmtree(work_c)
    # Write raw per-sample TSV
    ex_raw = os.path.exists(raw_tsv)
    with open(raw_tsv, "a" if ex_raw else "w", newline="") as f:
        w = csv.writer(f, delimiter="\t")
        if not ex_raw:
            w.writerow(["corpus", "sample_idx", "mode", "fn_idx", "tu_base", "fn_name", "body_toks", "fn_cyc",
                        "whole_same_fn", "whole_fn_pct", "whole_cyc_pct", "field_same_fn", "field_fn_pct", "field_cyc_pct"])
        w.writerows(raw_records)

    ex_sum = os.path.exists(summary_tsv)
    with open(summary_tsv, "a" if ex_sum else "w", newline="") as f:
        w = csv.writer(f, delimiter="\t")
        if not ex_sum:
            w.writerow(["corpus", "mode", "n_samples",
                        "fn_pct_min", "fn_pct_p10", "fn_pct_med", "fn_pct_p90",
                        "cyc_pct_min", "cyc_pct_p10", "cyc_pct_med", "cyc_pct_p90"])
        for mode, fp, cp in (("sameline", same_line_fn_pcts, same_line_cyc_pcts),
                             ("plus1line", plus1_fn_pcts, plus1_cyc_pcts)):
            row_s = [corpus, mode, len(fp),
                     f"{min(fp):.3f}", f"{pct(fp, 10):.3f}", f"{statistics.median(fp):.3f}", f"{pct(fp, 90):.3f}",
                     f"{min(cp):.3f}", f"{pct(cp, 10):.3f}", f"{statistics.median(cp):.3f}", f"{pct(cp, 90):.3f}"]
            w.writerow(row_s)
            print(f"[1FN {corpus:7s} {mode:9s}] n={len(fp)} | fn% p10={row_s[4]} med={row_s[5]} p90={row_s[6]} | cyc% min={row_s[7]} p10={row_s[8]} med={row_s[9]} p90={row_s[10]}", flush=True)

if __name__ == "__main__":
    run_corpus(sys.argv[1], sys.argv[2], sys.argv[3])
