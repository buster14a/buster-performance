#!/usr/bin/env python3
"""
Trial D (#7195) hardened functional equivalence suite v2 for D1v2 vs D0:
  - Fixes the pre-fix bug in run_trial_d_checks.py where exit-0 with missing or empty
    object returned rc=0 and was misclassified as ok=True / objs=len(units).
  - Enforces an explicit per-unit boolean `ok` independent of exit code:
      * pre-spawn lstat ENOENT (no stale output)
      * compiler exit code == 0
      * post-spawn regular file (S_ISREG), st_size >= 64
      * valid ELF64 little-endian ET_REL EM_X86_64 header (\x7fELF, class=2, data=1, e_type=1, e_machine=62)
      * verified expected corpus unit counts, source file existence, and source-set SHA-256
  - Distinguishes raw single-file .o SHA-256 from multi-unit aggregate manifest SHA-256.
  - Fixes --opt-capture-stats parsing (`wf_opt_capture: fns=... fallback_fns=...`).
  - Explicitly labels RAD corpora (raddbg, radbin, lnk) as effective -O0 even in outer -O2 run.
  - Verifies cross-pad sqlite3 + shell across all 8 D1v2 pads at exact timed flags (-w -c ...).
"""
import argparse
import concurrent.futures
import hashlib
import os
import re
import shutil
import stat
import struct
import subprocess
import sys
import tempfile

EPOCH = "1700000000"

EXPECTED_CORPUS_COUNTS = {
    "sqlite3": 1,
    "shell": 1,
    "lua33": 33,
    "musl1336": 1336,
    "ctest220": 220,
    "raddbg": 1,
    "radbin": 1,
    "lnk": 1,
}


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        while True:
            b = f.read(1 << 20)
            if not b:
                break
            h.update(b)
    return h.hexdigest()


def verify_elf64_rel_x86_64(path):
    """Fail-closed check: regular non-empty valid ELF64 little-endian x86-64 relocatable object."""
    if not os.path.lexists(path):
        return False, "missing_output"
    st = os.lstat(path)
    if not stat.S_ISREG(st.st_mode):
        return False, f"not_regular_file(mode={oct(st.st_mode)})"
    if st.st_size == 0:
        return False, "empty_0byte_output"
    if st.st_size < 64:
        return False, f"truncated_elf(size={st.st_size})"
    with open(path, "rb") as f:
        hdr = f.read(20)
    if len(hdr) < 20 or hdr[:4] != b"\x7fELF":
        return False, "bad_elf_magic"
    ei_class, ei_data, ei_ver = hdr[4], hdr[5], hdr[6]
    e_type, e_machine = struct.unpack_from("<HH", hdr, 16)
    if ei_class != 2 or ei_data != 1 or ei_ver != 1:
        return False, f"bad_elf_ident(class={ei_class},data={ei_data},ver={ei_ver})"
    if e_type != 1 or e_machine != 62:
        return False, f"not_x86_64_ET_REL(e_type={e_type},e_machine={e_machine})"
    return True, "ok"


def run_cmd(cmd, cwd=None, env=None):
    e = dict(os.environ if env is None else env)
    e["SOURCE_DATE_EPOCH"] = EPOCH
    return subprocess.run(cmd, cwd=cwd, env=e, stdout=subprocess.PIPE, stderr=subprocess.PIPE)


def detect_rad_sys_headers(clang_bin):
    p = subprocess.run(
        [clang_bin, "-E", "-x", "c", "-v", "/dev/null"],
        stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True,
    )
    inc = []
    inside = False
    for line in p.stderr.splitlines():
        if "#include <...> search starts here:" in line:
            inside = True
            continue
        if "End of search list." in line:
            break
        if inside:
            d = line.strip()
            if d and os.path.isdir(d):
                inc.extend(["-isystem", d])
    for pkg in ("x11", "xfixes", "xrandr", "xcursor", "gl", "freetype2", "fontconfig"):
        pc = subprocess.run(["pkg-config", "--cflags-only-I", pkg], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
        if pc.returncode == 0:
            for tok in pc.stdout.split():
                if tok not in inc:
                    inc.append(tok)
    return inc


def source_set_digest(corpus):
    h = hashlib.sha256()
    for u in corpus["units"]:
        full = u if os.path.isabs(u) else os.path.normpath(os.path.join(corpus["cwd"], u))
        if not os.path.isfile(full):
            raise FileNotFoundError(f"missing corpus source: {corpus['name']} -> {full}")
        sz = os.path.getsize(full)
        h.update(f"{os.path.basename(full)}:{sz}:{sha256_file(full)}\n".encode("ascii"))
    return h.hexdigest()


def load_corpora(inputs_root, clang_bin):
    sq = os.path.join(inputs_root, "corpus/sqlite")
    lua_src = os.path.join(inputs_root, "lua/src")
    musl_root = os.path.join(inputs_root, "corpus")
    ctest_dir = os.path.join(inputs_root, "c-testsuite/tests/single-exec")
    rad_build = os.path.join(inputs_root, "raddebugger/build")
    rad_sys = detect_rad_sys_headers(clang_bin)

    lua_units = sorted(
        os.path.join(lua_src, f)
        for f in os.listdir(lua_src)
        if f.endswith(".c") and f != "luac.c"
    )
    musl_src = os.path.join(musl_root, "libc/musl/src")
    parts = sorted(
        os.path.join(musl_src, d)
        for d in os.listdir(musl_src)
        if os.path.isdir(os.path.join(musl_src, d)) and not os.path.islink(os.path.join(musl_src, d))
    )
    musl_units = []
    musl_seen = set()
    for sub in ("/x86_64", ""):
        for part in parts:
            d = part + sub
            if not os.path.isdir(d):
                continue
            for fn in sorted(os.listdir(d)):
                fp = os.path.join(d, fn)
                if fn.endswith(".c") and os.path.isfile(fp) and not os.path.islink(fp) and fn not in musl_seen:
                    musl_seen.add(fn)
                    musl_units.append(fp)
    ctest_units = sorted(
        os.path.join(ctest_dir, f)
        for f in os.listdir(ctest_dir)
        if f.endswith(".c")
    )

    rad_flags = [
        "-c", "-w", "-O0", "-mcx16", "-DBUILD_DEBUG=1", "-D_GNU_SOURCE",
        "-D_USE_MATH_DEFINES", "-Dstrdup=_strdup", "-Dgnu_printf=printf",
        "-DLNX_WM_ICON=1", '-DBUILD_GIT_HASH="5b0d5f6"',
        "-DBUILD_GIT_HASH_FULL=5b0d5f67a46af5fffa52322e95a116dabf393103",
        "-nostdinc", "-I../src", "-I../local",
    ] + rad_sys

    corpora = [
        {
            "name": "sqlite3",
            "appends_o0": False,
            "cwd": None,
            "flags": ["-w", "-c", "-DSQLITE_THREADSAFE=0", "-DSQLITE_OMIT_LOAD_EXTENSION", f"-I{sq}"],
            "units": [os.path.join(sq, "sqlite3.c")],
        },
        {
            "name": "shell",
            "appends_o0": False,
            "cwd": None,
            "flags": ["-w", "-c", f"-I{sq}"],
            "units": [os.path.join(sq, "shell.c")],
        },
        {
            "name": "lua33",
            "appends_o0": False,
            "cwd": None,
            "flags": ["-w", "-std=gnu99", "-DLUA_COMPAT_5_3", "-DLUA_USE_LINUX", "-c"],
            "units": lua_units,
        },
        {
            "name": "musl1336",
            "appends_o0": False,
            "cwd": None,
            "flags": [
                "-w", "-std=c99", "-nostdinc", "-ffreestanding", "-D_XOPEN_SOURCE=700",
                f"-I{musl_root}/libc/musl/arch/x86_64",
                f"-I{musl_root}/libc/musl/arch/generic",
                f"-I{musl_root}/musl-generated/obj/src/internal",
                f"-I{musl_root}/libc/musl/src/include",
                f"-I{musl_root}/libc/musl/src/internal",
                f"-I{musl_root}/musl-generated/obj/include",
                f"-I{musl_root}/libc/musl/include",
                "-c",
            ],
            "units": musl_units,
        },
        {
            "name": "ctest220",
            "appends_o0": False,
            "cwd": None,
            "flags": ["-w", "-c"],
            "units": ctest_units,
        },
        {
            "name": "raddbg",
            "appends_o0": True,
            "cwd": rad_build,
            "flags": rad_flags,
            "units": ["../src/raddbg/raddbg_main.c"],
        },
        {
            "name": "radbin",
            "appends_o0": True,
            "cwd": rad_build,
            "flags": rad_flags,
            "units": ["../src/radbin/radbin_main.c"],
        },
        {
            "name": "lnk",
            "appends_o0": True,
            "cwd": rad_build,
            "flags": rad_flags,
            "units": ["../src/linker/lnk.c"],
        },
    ]
    for c in corpora:
        exp = EXPECTED_CORPUS_COUNTS[c["name"]]
        if len(c["units"]) != exp:
            raise RuntimeError(f"corpus {c['name']}: got {len(c['units'])} units != expected {exp}")
        c["src_set_sha256"] = source_set_digest(c)
    return corpora


def run_one_corpus(binary, corpus, outer_flag, jobs):
    """Fail-closed corpus runner: every unit carries an explicit boolean `ok` independent of `rc`."""
    work = tempfile.mkdtemp(prefix=f"corp_v2_{corpus['name']}_")
    try:
        units = corpus["units"]
        exp_n = EXPECTED_CORPUS_COUNTS.get(corpus["name"], len(units))

        def compile_idx(idx):
            u = units[idx]
            full_u = u if os.path.isabs(u) else os.path.normpath(os.path.join(corpus["cwd"], u))
            if not os.path.isfile(full_u):
                return {"idx": idx, "ok": False, "rc": -2, "bytes": 0, "sha256": "", "reason": f"missing_source:{full_u}"}
            out = os.path.join(work, f"u{idx:04d}.o")
            if os.path.lexists(out):
                return {"idx": idx, "ok": False, "rc": -3, "bytes": 0, "sha256": "", "reason": "stale_preexisting_output"}
            cmd = [binary, outer_flag] + corpus["flags"] + [u, "-o", out]
            p = run_cmd(cmd, cwd=corpus["cwd"])
            if p.returncode != 0:
                if os.path.lexists(out):
                    os.unlink(out)
                err = p.stderr.decode("utf-8", errors="replace")[:300].replace("\n", " ")
                return {"idx": idx, "ok": False, "rc": p.returncode, "bytes": 0, "sha256": "", "reason": f"nonzero_rc({p.returncode}):{err}"}
            elf_ok, elf_reason = verify_elf64_rel_x86_64(out)
            if not elf_ok:
                if os.path.lexists(out):
                    os.unlink(out)
                return {"idx": idx, "ok": False, "rc": p.returncode, "bytes": 0, "sha256": "", "reason": f"exit0_invalid_object:{elf_reason}"}
            sz = os.path.getsize(out)
            h = sha256_file(out)
            os.unlink(out)
            return {"idx": idx, "ok": True, "rc": 0, "bytes": sz, "sha256": h, "reason": "ok"}

        if len(units) == 1 or jobs <= 1:
            res = [compile_idx(i) for i in range(len(units))]
        else:
            with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as ex:
                res = list(ex.map(compile_idx, range(len(units))))

        res.sort(key=lambda x: x["idx"])
        good = [r for r in res if r["ok"]]
        bad = [r for r in res if not r["ok"]]
        count_ok = (len(units) == exp_n) and (len(good) == exp_n) and (len(bad) == 0)
        if not count_ok:
            first_reason = bad[0]["reason"] if bad else f"unit_count_mismatch({len(units)}!={exp_n})"
            first_rc = bad[0]["rc"] if bad else -4
            return {
                "name": corpus["name"],
                "ok": False,
                "rc": first_rc,
                "units": len(units),
                "objs": len(good),
                "bytes": sum(r["bytes"] for r in good),
                "digest_kind": "FAIL",
                "sha256": "FAIL",
                "err": first_reason,
                "appends_o0": corpus["appends_o0"],
                "src_set_sha256": corpus.get("src_set_sha256", ""),
            }

        if len(units) == 1:
            digest_kind = "raw_obj_sha256"
            agg = res[0]["sha256"]
        else:
            digest_kind = "agg_manifest_sha256"
            m = hashlib.sha256()
            for r in res:
                m.update(f"{r['idx']}:{r['bytes']}:{r['sha256']}\n".encode("ascii"))
            agg = m.hexdigest()
        return {
            "name": corpus["name"],
            "ok": True,
            "rc": 0,
            "units": len(units),
            "objs": len(good),
            "bytes": sum(r["bytes"] for r in good),
            "digest_kind": digest_kind,
            "sha256": agg,
            "err": "",
            "appends_o0": corpus["appends_o0"],
            "src_set_sha256": corpus.get("src_set_sha256", ""),
        }
    finally:
        shutil.rmtree(work, ignore_errors=True)


def run_cross_pad_sqlite_shell(d0_p0, d1v2_pad_dir, inputs_root):
    sq = os.path.join(inputs_root, "corpus/sqlite")
    pads = ["p0", "p528", "p1056", "p1584", "p2112", "p2640", "p3168", "p3696"]
    targets = [
        ("sqlite3", os.path.join(sq, "sqlite3.c"), ["-w", "-c", "-DSQLITE_THREADSAFE=0", "-DSQLITE_OMIT_LOAD_EXTENSION", f"-I{sq}"]),
        ("shell", os.path.join(sq, "shell.c"), ["-w", "-c", f"-I{sq}"]),
    ]
    lines = []
    all_ok = True
    work = tempfile.mkdtemp(prefix="xpad_v2_")
    try:
        for tname, src, flags in targets:
            assert os.path.isfile(src), f"missing {src}"
            ref_by_lvl = {}
            for lvl in ("-O0", "-O2"):
                ref_o = os.path.join(work, f"d0_{tname}_{lvl}.o")
                p = run_cmd([d0_p0, lvl] + flags + [src, "-o", ref_o])
                elf_ok, elf_r = verify_elf64_rel_x86_64(ref_o)
                assert p.returncode == 0 and elf_ok, (tname, lvl, p.returncode, elf_r)
                ref_sz = os.path.getsize(ref_o)
                ref_sha = sha256_file(ref_o)
                os.unlink(ref_o)
                ref_by_lvl[lvl] = (ref_sz, ref_sha)
                mismatches = []
                for pad in pads:
                    bin_p = os.path.join(d1v2_pad_dir, pad)
                    out_o = os.path.join(work, f"d1v2_{pad}_{tname}_{lvl}.o")
                    q = run_cmd([bin_p, lvl] + flags + [src, "-o", out_o])
                    e_ok, _ = verify_elf64_rel_x86_64(out_o)
                    ok = q.returncode == 0 and e_ok and sha256_file(out_o) == ref_sha
                    if os.path.lexists(out_o):
                        os.unlink(out_o)
                    if not ok:
                        mismatches.append(pad)
                eq_all = len(mismatches) == 0
                all_ok = all_ok and eq_all
                lines.append(
                    f"  {tname:8s} {lvl}: D0 p0 ({ref_sz} B, raw_obj_sha256={ref_sha[:16]}) == all 8 D1v2 pads (p0..p3696): {eq_all}"
                    + (f" MISMATCH={mismatches}" if mismatches else "")
                )
            distinct = ref_by_lvl["-O0"][1] != ref_by_lvl["-O2"][1]
            all_ok = all_ok and distinct
            lines.append(f"  {tname:8s} -O0 vs -O2 distinct: {distinct} ({ref_by_lvl['-O0'][0]} B vs {ref_by_lvl['-O2'][0]} B)")
    finally:
        shutil.rmtree(work, ignore_errors=True)
    return all_ok, lines


MIXED_C = r"""
#include <stdio.h>

static int clog = 0;
static void on_clean(int* p) { clog += *p; }
static int helper_add(int a, int b) { return a + b; }

__attribute__((noinline))
int walk_all_cases(int n)
{
    int s = 0;
    int a = 1, b = 2;
    a = b;
    a = 5;
    ((void)(0));
    ;
    if (n > 2)
        if (n > 4)
            s += 10;
        else
            s += 20;
    else
        s += 30;
    int i = 0;
    while (i < n)
    {
        if (i == 1) { i++; continue; }
        s += helper_add(i, a);
        i++;
    }
    for (int j = 0; j < 3; j++)
        s += j;
    switch (n)
    {
    case 5: s += 7; break;
    default: s += 1; break;
    }
    goto done_lbl;
    s += 999;
done_lbl:
    return s;
}

__attribute__((noinline))
double fallback_complex(double x)
{
    _Complex double z = x + 3.0;
    return __real__ z + 14.0;
}

__attribute__((noinline))
int fallback_cleanup(int v)
{
    int x __attribute__((cleanup(on_clean))) = v;
    return x - 1;
}

int main(void)
{
    int r1 = walk_all_cases(5);
    double r2 = fallback_complex(0.0);
    int r3 = fallback_cleanup(12);
    int r4 = walk_all_cases(3) - 34;
    printf("r1=%d r2=%.1f r3=%d r4=%d clog=%d\n", r1, r2, r3, r4, clog);
    return 0;
}
"""


def parse_capture_stats(text):
    """Parse real `wf_opt_capture: fns=... fallback_fns=... body_toks=... total_bytes=...` line."""
    m = re.search(r"wf_opt_capture:\s+fns=(\d+).*?body_toks=(\d+).*?fallback_fns=(\d+).*?total_bytes=(\d+)", text)
    if not m:
        return None
    return {
        "fns": int(m.group(1)),
        "body_toks": int(m.group(2)),
        "fallback_fns": int(m.group(3)),
        "total_bytes": int(m.group(4)),
    }


def run_opt_spmd_mixed_runtime(d0, d1v2, clang_bin, repo_root, inputs_root):
    lines = ["# Trial D (D1v2) --opt-list, --opt-verify, --opt-capture-stats, SPMD, Mixed Fallback & Runtime Proofs (v2)\n"]
    all_ok = True
    work = tempfile.mkdtemp(prefix="d1v2_probes_v2_")
    try:
        sq = os.path.join(inputs_root, "corpus/sqlite")

        def cmp_pair(label, args_a, expect_rc=None, expect_stderr_substr=None, require_capture=False):
            nonlocal all_ok
            oa = os.path.join(work, "a.o")
            ob = os.path.join(work, "b.o")
            for p in (oa, ob):
                if os.path.lexists(p):
                    os.unlink(p)
            pa = run_cmd([d0] + args_a + ["-o", oa])
            pb = run_cmd([d1v2] + args_a + ["-o", ob])
            ea = os.path.lexists(oa)
            eb = os.path.lexists(ob)
            if pa.returncode == 0 and pb.returncode == 0:
                oka, ra = verify_elf64_rel_x86_64(oa)
                okb, rb = verify_elf64_rel_x86_64(ob)
                if oka and okb:
                    sa, sb = sha256_file(oa), sha256_file(ob)
                    obj_eq = (sa == sb)
                    obj_note = f"{os.path.getsize(oa)} B, raw_obj_sha256={sa[:16]}"
                else:
                    obj_eq = False
                    obj_note = f"INVALID_ELF(a={ra},b={rb})"
            elif pa.returncode != 0 and pb.returncode != 0 and not ea and not eb:
                obj_eq = True
                obj_note = "NONE (rejected)"
            else:
                obj_eq = False
                obj_note = f"STATE_DIFF(rc={pa.returncode}/{pb.returncode},exists={ea}/{eb})"
            out_eq = pa.stdout == pb.stdout
            err_eq = pa.stderr == pb.stderr
            rc_eq = pa.returncode == pb.returncode
            rc_ok = (expect_rc is None) or (pa.returncode == expect_rc and pb.returncode == expect_rc)
            err_txt = pa.stderr.decode("utf-8", errors="replace").strip()
            out_txt = pa.stdout.decode("utf-8", errors="replace").strip()
            sub_ok = (expect_stderr_substr is None) or (expect_stderr_substr in err_txt)
            cap = parse_capture_stats(err_txt)
            cap_ok = (not require_capture) or (cap is not None and cap["fns"] > 0 and cap["fallback_fns"] > 0)
            ok = rc_eq and rc_ok and obj_eq and out_eq and err_eq and sub_ok and cap_ok
            all_ok = all_ok and ok
            opt_n = sum(1 for ln in (out_txt + "\n" + err_txt).splitlines() if "optimized verified" in ln)
            o0_n = sum(1 for ln in (out_txt + "\n" + err_txt).splitlines() if ln.endswith(" O0"))
            cap_s = f"cap_fns={cap['fns']},cap_fallback={cap['fallback_fns']},cap_toks={cap['body_toks']}" if cap else "cap=none"
            lines.append(
                f"  [{'PASS' if ok else 'FAIL'}] {label}: rc={pa.returncode}/{pb.returncode} (expect={expect_rc}) "
                f"obj_eq={obj_eq} ({obj_note}) stdout_eq={out_eq} stderr_eq={err_eq} opt_verified={opt_n} o0_fns={o0_n} {cap_s}"
            )
            lines.append(f"    cmd: <driver> {' '.join(args_a)} -o <out.o>")
            if err_txt and len(err_txt) <= 600:
                for ln in err_txt.splitlines():
                    lines.append(f"    stderr: {ln}")
            elif err_txt:
                elns = err_txt.splitlines()
                lines.append(f"    stderr ({len(elns)} lines; first 3 / last 2): " + " | ".join(elns[:3] + ["..."] + elns[-2:]))
            return oa, ob, pa, pb

        lines.append("## 1. SQLite3 & Shell (Exact Sweep -D Flags): --opt-capture-stats (-O0) and --opt-list --opt-verify (-O2)")
        cmp_pair(
            "sqlite3 -O0 --opt-capture-stats [sweep -D flags]",
            ["-O0", "--opt-capture-stats", "-w", "-c", "-DSQLITE_THREADSAFE=0", "-DSQLITE_OMIT_LOAD_EXTENSION", f"-I{sq}", os.path.join(sq, "sqlite3.c")],
            expect_rc=0, require_capture=True,
        )
        cmp_pair(
            "sqlite3 -O2 --opt-list --opt-verify [sweep -D flags]",
            ["-O2", "--opt-list", "--opt-verify", "-w", "-c", "-DSQLITE_THREADSAFE=0", "-DSQLITE_OMIT_LOAD_EXTENSION", f"-I{sq}", os.path.join(sq, "sqlite3.c")],
            expect_rc=0,
        )
        cmp_pair(
            "shell   -O0 --opt-capture-stats [sweep flags]",
            ["-O0", "--opt-capture-stats", "-w", "-c", f"-I{sq}", os.path.join(sq, "shell.c")],
            expect_rc=0, require_capture=True,
        )
        cmp_pair(
            "shell   -O2 --opt-list --opt-verify [sweep flags]",
            ["-O2", "--opt-list", "--opt-verify", "-w", "-c", f"-I{sq}", os.path.join(sq, "shell.c")],
            expect_rc=0,
        )

        lines.append("\n## 2. SPMD Fixtures: Verified Source Existence, SHA-256, Passing (-march=x86-64-v4) & Expected Rejections")
        spmd_dir = os.path.join(repo_root, "src/samples/compiler/opt/spmd")
        for fn in ("lanes.c", "reduce.c", "bad.c"):
            fp = os.path.join(spmd_dir, fn)
            assert os.path.isfile(fp), f"MISSING SPMD source: {fp}"
            lines.append(f"  source_verified: {fp} size={os.path.getsize(fp)} B sha256={sha256_file(fp)}")

        lanes_c = os.path.join(spmd_dir, "lanes.c")
        reduce_c = os.path.join(spmd_dir, "reduce.c")
        bad_c = os.path.join(spmd_dir, "bad.c")

        cmp_pair("spmd/lanes.c -O0 -march=x86-64-v4 --opt-report (serial fallback)", ["-O0", "-march=x86-64-v4", "--opt-verify", "--opt-report", "-c", lanes_c], expect_rc=0, expect_stderr_substr="1 lane (serial)")
        cmp_pair("spmd/lanes.c -O2 -march=x86-64-v4 --spmd-report --opt-strict", ["-O2", "-march=x86-64-v4", "--opt-verify", "--spmd-report", "--opt-strict", "--spmd-lanes=16", "-c", lanes_c], expect_rc=0, expect_stderr_substr="16 lanes")
        cmp_pair("spmd/reduce.c -O0 -march=x86-64-v4 --opt-report (PASS, 16 lanes)", ["-O0", "-march=x86-64-v4", "--opt-verify", "--opt-report", "-ffp-contract=off", "--spmd-lanes=8", "-c", reduce_c], expect_rc=0, expect_stderr_substr="16 lanes")
        cmp_pair("spmd/reduce.c -O2 -march=x86-64-v4 --opt-report (PASS, 16 lanes)", ["-O2", "-march=x86-64-v4", "--opt-verify", "--opt-report", "-ffp-contract=off", "--spmd-lanes=8", "-c", reduce_c], expect_rc=0, expect_stderr_substr="16 lanes")
        cmp_pair("spmd/reduce.c -O0 NO -march (EXPECTED REJECT: target lacks AVX-512)", ["-O0", "--opt-verify", "-c", reduce_c], expect_rc=1, expect_stderr_substr="the target lacks AVX-512")
        cmp_pair("spmd/reduce.c -O2 NO -march (EXPECTED REJECT: target lacks AVX-512)", ["-O2", "--opt-verify", "-c", reduce_c], expect_rc=1, expect_stderr_substr="the target lacks AVX-512")
        cmp_pair("spmd/bad.c -O0 -march=x86-64-v4 -DBUSTER_CASE=0 (valid control PASS)", ["-O0", "-march=x86-64-v4", "--opt-verify", "-DBUSTER_CASE=0", "-c", bad_c], expect_rc=0)
        cmp_pair("spmd/bad.c -O2 -march=x86-64-v4 -DBUSTER_CASE=0 (valid control PASS)", ["-O2", "-march=x86-64-v4", "--opt-verify", "-DBUSTER_CASE=0", "-c", bad_c], expect_rc=0)
        cmp_pair("spmd/bad.c -O0 -march=x86-64-v4 -DBUSTER_CASE=1 (EXPECTED REJECT: expected one index)", ["-O0", "-march=x86-64-v4", "--opt-verify", "-DBUSTER_CASE=1", "-c", bad_c], expect_rc=1, expect_stderr_substr="expected one index")
        cmp_pair("spmd/bad.c -O2 -march=x86-64-v4 -DBUSTER_CASE=1 (EXPECTED REJECT: expected one index)", ["-O2", "-march=x86-64-v4", "--opt-verify", "-DBUSTER_CASE=1", "-c", bad_c], expect_rc=1, expect_stderr_substr="expected one index")

        lines.append("\n## 3. Mixed Optimized/Fallback TU & Compile/Link/Run Equivalence vs D0 and Clang")
        mixed_c = os.path.join(work, "mixed_walk_test.c")
        with open(mixed_c, "w", encoding="utf-8") as f:
            f.write(MIXED_C)
        cmp_pair("mixed_walk_test -O0 --opt-list --opt-verify", ["-O0", "--opt-list", "--opt-verify", "-c", mixed_c], expect_rc=0)
        _, _, _, pb2 = cmp_pair("mixed_walk_test -O2 --opt-list --opt-verify", ["-O2", "--opt-list", "--opt-verify", "-c", mixed_c], expect_rc=0)
        opt_text = (pb2.stdout + pb2.stderr).decode("utf-8", errors="replace")
        for req in ("on_clean optimized verified", "walk_all_cases optimized verified", "fallback_complex O0", "fallback_cleanup O0", "main optimized verified"):
            if req not in opt_text:
                all_ok = False
                lines.append(f"  [FAIL] missing expected --opt-list line: {req}")

        ref_out = None
        for tag, comp, lvl in (
            ("clang -O0", clang_bin, "-O0"),
            ("clang -O2", clang_bin, "-O2"),
            ("D0    -O0", d0, "-O0"),
            ("D1v2  -O0", d1v2, "-O0"),
            ("D0    -O2", d0, "-O2"),
            ("D1v2  -O2", d1v2, "-O2"),
        ):
            obj = os.path.join(work, f"run_{tag.replace(' ', '_')}.o")
            exe = os.path.join(work, f"run_{tag.replace(' ', '_')}")
            pc = run_cmd([comp, lvl, "-c", mixed_c, "-o", obj])
            e_ok, _ = verify_elf64_rel_x86_64(obj)
            pl = run_cmd([clang_bin, "-no-pie", obj, "-o", exe]) if (pc.returncode == 0 and e_ok) else None
            pr = run_cmd([exe]) if (pl and pl.returncode == 0) else None
            out_s = pr.stdout.decode("utf-8", errors="replace").strip() if pr else ""
            if ref_out is None:
                ref_out = out_s
            ok = pc.returncode == 0 and e_ok and pl is not None and pl.returncode == 0 and pr is not None and pr.returncode == 0 and out_s == ref_out
            all_ok = all_ok and ok
            lines.append(f"  [RUN {tag}] ok={ok} rc={pr.returncode if pr else -1} stdout={out_s!r}")

        lines.append(f"\n=== ALL --opt-list, --opt-verify, --opt-capture-stats, SPMD, MIXED-FALLBACK & RUNTIME PROOFS (v2): {'PASS' if all_ok else 'FAIL'} ===")
    finally:
        shutil.rmtree(work, ignore_errors=True)
    return all_ok, lines


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--d0", required=True)
    ap.add_argument("--d1v2", required=True)
    ap.add_argument("--d1v2-pads", required=True)
    ap.add_argument("--clang", required=True)
    ap.add_argument("--repo", required=True)
    ap.add_argument("--inputs", required=True)
    ap.add_argument("--out-dir", required=True)
    ap.add_argument("--jobs", type=int, default=4)
    args = ap.parse_args()

    os.makedirs(os.path.join(args.out_dir, "matrices"), exist_ok=True)
    os.makedirs(os.path.join(args.out_dir, "probes"), exist_ok=True)

    corpora = load_corpora(args.inputs, args.clang)
    assert sum(len(c["units"]) for c in corpora) == 1594

    results = {}
    for arm_name, bin_path in (("d0", args.d0), ("d1v2", args.d1v2)):
        for lvl_tag, lvl_flag in (("o0", "-O0"), ("o2", "-O2")):
            rows = [run_one_corpus(bin_path, c, lvl_flag, args.jobs) for c in corpora]
            results[(arm_name, lvl_tag)] = rows
            tsv_p = os.path.join(args.out_dir, "matrices", f"corpora8-v2-{arm_name}-{lvl_tag}.tsv")
            with open(tsv_p, "w", encoding="utf-8") as f:
                for r in rows:
                    eff = "-O0 (corpora.h appends -O0)" if r["appends_o0"] else lvl_flag
                    f.write(
                        f"{r['name']}\t{'OK' if r['ok'] else 'FAIL'}\trc={r['rc']}\tunits={r['units']}\tobjs={r['objs']}"
                        f"\tbytes={r['bytes']}\tdigest_kind={r['digest_kind']}\tsha256={r['sha256']}"
                        f"\tsrc_set_sha256={r['src_set_sha256'][:16]}\teffective_level={eff}\n"
                    )

    corp_ok = True
    summary = [
        "# Trial D (D1v2 vs D0) Hardened v2 8-Corpora Functional Equivalence (SOURCE_DATE_EPOCH=1700000000)",
        "# Authoritative batched C verifier (corpora.h): trial-a/tools/check_8_corpora (manifest sha256 over sorted .o files).",
        "# This v2 per-unit verifier checks regular non-empty ELF64 ET_REL x86-64 headers, expected counts, and source-set digests,",
        "# distinguishing raw single-file .o SHA-256 (`raw_obj_sha256`) from multi-unit aggregate hashes (`agg_manifest_sha256`).",
        "# Note: raddbg, radbin, and lnk append -O0 inside BUSTER_WF_CORPUS_RAD_FLAGS in corpora.h (NOT claimed as optimized equivalence).",
        "",
    ]
    for lvl_tag, lvl_flag in (("o0", "-O0"), ("o2", "-O2")):
        summary.append(f"## Level {lvl_flag}")
        for r0, r1, r0_o0 in zip(results[("d0", lvl_tag)], results[("d1v2", lvl_tag)], results[("d0", "o0")]):
            eq = (
                r0["ok"] and r1["ok"]
                and r0["objs"] == r0["units"] and r1["objs"] == r1["units"]
                and r0["bytes"] > 0 and r0["bytes"] == r1["bytes"]
                and r0["sha256"] == r1["sha256"]
            )
            corp_ok = corp_ok and eq
            if lvl_tag == "o2":
                if r0["appends_o0"]:
                    eff_note = "effective=-O0 [corpora.h appends -O0; NOT optimized equivalence]"
                    if r0["sha256"] != r0_o0["sha256"]:
                        corp_ok = False
                else:
                    distinct = r0["sha256"] != r0_o0["sha256"]
                    corp_ok = corp_ok and distinct
                    eff_note = f"effective=-O2 [optimized; distinct_from_O0={distinct}, {r0_o0['bytes']}B->{r0['bytes']}B]"
            else:
                eff_note = "effective=-O0"
            summary.append(
                f"  {r0['name']:10s} units={r0['units']:4d} objs={r0['objs']:4d}/{r1['objs']:4d} eq={eq} "
                f"bytes={r0['bytes']:8d} {r0['digest_kind']}={r0['sha256'][:16]} src_set={r0['src_set_sha256'][:16]} {eff_note}"
            )
    summary.append(f"\n=== 8-CORPORA EQUIVALENCE v2 (1,594 units x 2 levels): {'PASS' if corp_ok else 'FAIL'} ===")

    xpad_ok, xpad_lines = run_cross_pad_sqlite_shell(args.d0, args.d1v2_pads, args.inputs)
    summary.append("\n## Cross-Pad Equality (All 8 D1v2 Pads p0..p3696 vs D0 p0 on sqlite3.c AND shell.c at exact sweep flags)")
    summary.extend(xpad_lines)
    summary.append(f"=== CROSS-PAD SQLITE3 + SHELL v2 (-O0 & -O2): {'PASS' if xpad_ok else 'FAIL'} ===")

    with open(os.path.join(args.out_dir, "matrices", "corpora8-v2-d0-vs-d1v2-summary.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(summary) + "\n")
    print("\n".join(summary))

    opt_ok, opt_lines = run_opt_spmd_mixed_runtime(args.d0, args.d1v2, args.clang, args.repo, args.inputs)
    with open(os.path.join(args.out_dir, "probes", "d1v2-opt-list-verify-fallback-spmd-run-v2.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(opt_lines) + "\n")
    print("\n".join(opt_lines))

    sys.exit(0 if (corp_ok and xpad_ok and opt_ok) else 1)


if __name__ == "__main__":
    main()
