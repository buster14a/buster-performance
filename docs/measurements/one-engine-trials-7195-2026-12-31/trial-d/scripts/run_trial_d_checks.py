#!/usr/bin/env python3
"""
Trial D (#7195) comprehensive functional equivalence suite for D1v2 vs D0:
  1. 8 pinned corpora (1,594 units) at -O0 and -O2 with SOURCE_DATE_EPOCH=1700000000,
     explicitly labeling RAD corpora (raddbg, radbin, lnk) as effective -O0 because
     corpora.h appends -O0 even when outer -O2 is passed.
  2. Cross-pad equality across all 8 pads (p0..p3696) for BOTH sqlite3.c and shell.c
     at BOTH -O0 and -O2 (exact corpora.h flags).
  3. --opt-list, --opt-verify, --opt-capture-stats, SPMD (explicit file existence,
     SHA-256, raw diagnostics, passing -march=x86-64-v4 cases AND deliberate rejecting
     cases), mixed-TU optimized+fallback, and compile/link/run vs D0 and clang.
"""
import argparse
import concurrent.futures
import hashlib
import os
import shutil
import subprocess
import sys
import tempfile

EPOCH = "1700000000"


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        while True:
            b = f.read(1 << 20)
            if not b:
                break
            h.update(b)
    return h.hexdigest()


def run_cmd(cmd, cwd=None, env=None):
    e = dict(os.environ if env is None else env)
    e["SOURCE_DATE_EPOCH"] = EPOCH
    return subprocess.run(cmd, cwd=cwd, env=e, stdout=subprocess.PIPE, stderr=subprocess.PIPE)


def detect_rad_sys_headers(clang_bin):
    """Same system-header discovery used by corpora.h / wf_gates (--rad-system-headers)."""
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
    # Also pkg-config include paths if needed by raddbg/radbin/lnk
    for pkg in ("x11", "xfixes", "xrandr", "xcursor", "gl", "freetype2", "fontconfig"):
        pc = subprocess.run(["pkg-config", "--cflags-only-I", pkg], stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
        if pc.returncode == 0:
            for tok in pc.stdout.split():
                if tok not in inc:
                    inc.append(tok)
    return inc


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

    return [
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


def run_one_corpus(binary, corpus, outer_flag, jobs):
    work = tempfile.mkdtemp(prefix=f"corp_{corpus['name']}_")
    try:
        units = corpus["units"]
        def compile_idx(idx):
            u = units[idx]
            out = os.path.join(work, f"u{idx:04d}.o")
            cmd = [binary, outer_flag] + corpus["flags"] + [u, "-o", out]
            p = run_cmd(cmd, cwd=corpus["cwd"])
            if p.returncode != 0 or not os.path.isfile(out) or os.path.getsize(out) == 0:
                return (idx, p.returncode, 0, "", p.stderr.decode("utf-8", errors="replace")[:400])
            sz = os.path.getsize(out)
            h = sha256_file(out)
            os.unlink(out)
            return (idx, 0, sz, h, "")

        if len(units) == 1 or jobs <= 1:
            res = [compile_idx(i) for i in range(len(units))]
        else:
            with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as ex:
                res = list(ex.map(compile_idx, range(len(units))))

        res.sort(key=lambda x: x[0])
        bad = [r for r in res if r[1] != 0]
        if bad:
            return {
                "name": corpus["name"],
                "ok": False,
                "rc": bad[0][1],
                "units": len(units),
                "objs": len(units) - len(bad),
                "bytes": sum(r[2] for r in res),
                "sha256": "FAIL",
                "err": bad[0][4],
                "appends_o0": corpus["appends_o0"],
            }
        # Match previous corpora8 aggregate hash: sha256 of per-unit "idx sha256\n" (or raw file hash for 1-unit? Let's hash each unit consistently)
        # Wait: let's match exact sha256 of the single object when len==1 OR manifest hash for multi-unit so it's crystal clear!
        if len(units) == 1:
            agg = res[0][3]
        else:
            m = hashlib.sha256()
            for idx, _, sz, h, _ in res:
                m.update(f"{idx}:{sz}:{h}\n".encode("ascii"))
            agg = m.hexdigest()
        return {
            "name": corpus["name"],
            "ok": True,
            "rc": 0,
            "units": len(units),
            "objs": len(units),
            "bytes": sum(r[2] for r in res),
            "sha256": agg,
            "err": "",
            "appends_o0": corpus["appends_o0"],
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
    work = tempfile.mkdtemp(prefix="xpad_")
    try:
        for tname, src, flags in targets:
            ref_by_lvl = {}
            for lvl in ("-O0", "-O2"):
                ref_o = os.path.join(work, f"d0_{tname}_{lvl}.o")
                p = run_cmd([d0_p0, lvl] + flags + [src, "-o", ref_o])
                assert p.returncode == 0 and os.path.isfile(ref_o) and os.path.getsize(ref_o) > 0
                ref_sz = os.path.getsize(ref_o)
                ref_sha = sha256_file(ref_o)
                os.unlink(ref_o)
                ref_by_lvl[lvl] = (ref_sz, ref_sha)
                mismatches = []
                for pad in pads:
                    bin_p = os.path.join(d1v2_pad_dir, pad)
                    out_o = os.path.join(work, f"d1v2_{pad}_{tname}_{lvl}.o")
                    q = run_cmd([bin_p, lvl] + flags + [src, "-o", out_o])
                    ok = q.returncode == 0 and os.path.isfile(out_o) and sha256_file(out_o) == ref_sha
                    if os.path.exists(out_o):
                        os.unlink(out_o)
                    if not ok:
                        mismatches.append(pad)
                eq_all = len(mismatches) == 0
                all_ok = all_ok and eq_all
                lines.append(
                    f"  {tname:8s} {lvl}: D0 p0 ({ref_sz} B, sha256={ref_sha[:16]}) == all 8 D1v2 pads (p0..p3696): {eq_all}"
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


def run_opt_spmd_mixed_runtime(d0, d1v2, clang_bin, repo_root, inputs_root):
    lines = ["# Trial D (D1v2) --opt-list, --opt-verify, SPMD, Mixed Fallback & Compile/Link/Run Equivalence Proofs\n"]
    all_ok = True
    work = tempfile.mkdtemp(prefix="d1v2_probes_")
    try:
        sq = os.path.join(inputs_root, "corpus/sqlite")

        def cmp_pair(label, args_a, args_b=None, expect_rc=None, expect_stderr_substr=None, expect_stdout_substr=None):
            nonlocal all_ok
            if args_b is None:
                args_b = args_a
            oa = os.path.join(work, "a.o")
            ob = os.path.join(work, "b.o")
            for p in (oa, ob):
                if os.path.exists(p):
                    os.unlink(p)
            pa = run_cmd([d0] + args_a + ["-o", oa])
            pb = run_cmd([d1v2] + args_b + ["-o", ob])
            ea = os.path.isfile(oa)
            eb = os.path.isfile(ob)
            if ea and eb:
                sa, sb = sha256_file(oa), sha256_file(ob)
                obj_eq = (sa == sb) and os.path.getsize(oa) > 0
                obj_note = f"{os.path.getsize(oa)} B, sha256={sa[:16]}"
            elif not ea and not eb:
                obj_eq = (pa.returncode != 0 and pb.returncode != 0)
                obj_note = "NONE (rejected)"
            else:
                obj_eq = False
                obj_note = f"PRESENCE_DIFF(a={ea},b={eb})"
            out_eq = pa.stdout == pb.stdout
            err_eq = pa.stderr == pb.stderr
            rc_eq = pa.returncode == pb.returncode
            rc_ok = (expect_rc is None) or (pa.returncode == expect_rc and pb.returncode == expect_rc)
            err_txt = pa.stderr.decode("utf-8", errors="replace").strip()
            out_txt = pa.stdout.decode("utf-8", errors="replace").strip()
            sub_ok = True
            if expect_stderr_substr and expect_stderr_substr not in err_txt:
                sub_ok = False
            if expect_stdout_substr and expect_stdout_substr not in out_txt:
                sub_ok = False
            ok = rc_eq and rc_ok and obj_eq and out_eq and err_eq and sub_ok
            all_ok = all_ok and ok
            opt_n = sum(1 for ln in (out_txt + "\n" + err_txt).splitlines() if "optimized verified" in ln)
            fb_n = sum(1 for ln in (out_txt + "\n" + err_txt).splitlines() if ln.endswith(" O0") or "captured=" in ln)
            lines.append(
                f"  [{'PASS' if ok else 'FAIL'}] {label}: rc={pa.returncode}/{pb.returncode} (expect={expect_rc}) "
                f"obj_eq={obj_eq} ({obj_note}) stdout_eq={out_eq} stderr_eq={err_eq} opt_verified={opt_n} fb_or_cap={fb_n}"
            )
            lines.append(f"    cmd: <driver> {' '.join(args_a)} -o <out.o>")
            if err_txt and len(err_txt) <= 600:
                for ln in err_txt.splitlines():
                    lines.append(f"    stderr: {ln}")
            elif err_txt:
                elns = err_txt.splitlines()
                lines.append(f"    stderr ({len(elns)} lines; first 3 / last 2): " + " | ".join(elns[:3] + ["..."] + elns[-2:]))
            return oa, ob, pa, pb

        lines.append("## 1. SQLite3 & Shell: --opt-capture-stats (-O0) and --opt-list --opt-verify (-O2)")
        cmp_pair("sqlite3 -O0 --opt-capture-stats", ["-O0", "--opt-capture-stats", "-w", "-c", "-DSQLITE_THREADSAFE=0", "-DSQLITE_OMIT_LOAD_EXTENSION", f"-I{sq}", os.path.join(sq, "sqlite3.c")], expect_rc=0)
        cmp_pair("sqlite3 -O2 --opt-list --opt-verify", ["-O2", "--opt-list", "--opt-verify", "-w", "-c", "-DSQLITE_THREADSAFE=0", "-DSQLITE_OMIT_LOAD_EXTENSION", f"-I{sq}", os.path.join(sq, "sqlite3.c")], expect_rc=0)
        cmp_pair("shell   -O0 --opt-capture-stats", ["-O0", "--opt-capture-stats", "-w", "-c", f"-I{sq}", os.path.join(sq, "shell.c")], expect_rc=0)
        cmp_pair("shell   -O2 --opt-list --opt-verify", ["-O2", "--opt-list", "--opt-verify", "-w", "-c", f"-I{sq}", os.path.join(sq, "shell.c")], expect_rc=0)

        lines.append("\n## 2. SPMD Fixtures: Verified Source Existence, SHA-256, Passing (-march=x86-64-v4) & Expected Rejections")
        spmd_dir = os.path.join(repo_root, "src/samples/compiler/opt/spmd")
        for fn in ("lanes.c", "reduce.c", "bad.c"):
            fp = os.path.join(spmd_dir, fn)
            assert os.path.isfile(fp), f"MISSING SPMD source: {fp}"
            lines.append(f"  source_verified: {fp} size={os.path.getsize(fp)} B sha256={sha256_file(fp)}")

        lanes_c = os.path.join(spmd_dir, "lanes.c")
        reduce_c = os.path.join(spmd_dir, "reduce.c")
        bad_c = os.path.join(spmd_dir, "bad.c")

        # Passing cases (matching gates_spmd.c)
        cmp_pair("spmd/lanes.c -O0 -march=x86-64-v4 --opt-report (serial fallback)", ["-O0", "-march=x86-64-v4", "--opt-verify", "--opt-report", "-c", lanes_c], expect_rc=0, expect_stderr_substr="1 lane (serial)")
        cmp_pair("spmd/lanes.c -O2 -march=x86-64-v4 --spmd-report --opt-strict", ["-O2", "-march=x86-64-v4", "--opt-verify", "--spmd-report", "--opt-strict", "--spmd-lanes=16", "-c", lanes_c], expect_rc=0, expect_stderr_substr="16 lanes")
        cmp_pair("spmd/reduce.c -O0 -march=x86-64-v4 --opt-report (PASS, 16 lanes)", ["-O0", "-march=x86-64-v4", "--opt-verify", "--opt-report", "-ffp-contract=off", "--spmd-lanes=8", "-c", reduce_c], expect_rc=0, expect_stderr_substr="16 lanes")
        cmp_pair("spmd/reduce.c -O2 -march=x86-64-v4 --opt-report (PASS, 16 lanes)", ["-O2", "-march=x86-64-v4", "--opt-verify", "--opt-report", "-ffp-contract=off", "--spmd-lanes=8", "-c", reduce_c], expect_rc=0, expect_stderr_substr="16 lanes")
        # Deliberate expected-reject cases (explaining prior D1 reduce.c/bad.c rc=1 explicitly!)
        cmp_pair("spmd/reduce.c -O0 NO -march (EXPECTED REJECT: target lacks AVX-512)", ["-O0", "--opt-verify", "-c", reduce_c], expect_rc=1, expect_stderr_substr="the target lacks AVX-512")
        cmp_pair("spmd/reduce.c -O2 NO -march (EXPECTED REJECT: target lacks AVX-512)", ["-O2", "--opt-verify", "-c", reduce_c], expect_rc=1, expect_stderr_substr="the target lacks AVX-512")
        cmp_pair("spmd/bad.c -O0 -march=x86-64-v4 -DBUSTER_CASE=0 (valid control PASS)", ["-O0", "-march=x86-64-v4", "--opt-verify", "-DBUSTER_CASE=0", "-c", bad_c], expect_rc=0)
        cmp_pair("spmd/bad.c -O2 -march=x86-64-v4 -DBUSTER_CASE=0 (valid control PASS)", ["-O2", "-march=x86-64-v4", "--opt-verify", "-DBUSTER_CASE=0", "-c", bad_c], expect_rc=0)
        cmp_pair("spmd/bad.c -O0 -march=x86-64-v4 -DBUSTER_CASE=1 (EXPECTED REJECT: expected one index)", ["-O0", "-march=x86-64-v4", "--opt-verify", "-DBUSTER_CASE=1", "-c", bad_c], expect_rc=1, expect_stderr_substr="expected one index")
        cmp_pair("spmd/bad.c -O2 -march=x86-64-v4 -DBUSTER_CASE=1 (EXPECTED REJECT: expected one index)", ["-O2", "-march=x86-64-v4", "--opt-verify", "-DBUSTER_CASE=1", "-c", bad_c], expect_rc=1, expect_stderr_substr="expected one index")
        cmp_pair("spmd/bad.c -O0 NO -DBUSTER_CASE / NO -march (EXPECTED REJECT: #error + lacks AVX-512)", ["-O0", "-c", bad_c], expect_rc=1, expect_stderr_substr="#error directive")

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

        # Link and execute all 6 combinations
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
            pl = run_cmd([clang_bin, "-no-pie", obj, "-o", exe])
            pr = run_cmd([exe])
            out_s = pr.stdout.decode("utf-8", errors="replace").strip()
            if ref_out is None:
                ref_out = out_s
            ok = pc.returncode == 0 and pl.returncode == 0 and pr.returncode == 0 and out_s == ref_out
            all_ok = all_ok and ok
            lines.append(f"  [RUN {tag}] ok={ok} rc={pr.returncode} stdout={out_s!r}")

        lines.append(f"\n=== ALL --opt-list, --opt-verify, SPMD, MIXED-FALLBACK & RUNTIME PROOFS: {'PASS' if all_ok else 'FAIL'} ===")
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
    total_units = sum(len(c["units"]) for c in corpora)
    assert total_units == 1594, f"Expected 1594 corpus units, got {total_units}"

    # 1. 8 corpora at -O0 and -O2 for D0 and D1v2
    results = {}
    for arm_name, bin_path in (("d0", args.d0), ("d1v2", args.d1v2)):
        for lvl_tag, lvl_flag in (("o0", "-O0"), ("o2", "-O2")):
            rows = []
            for c in corpora:
                r = run_one_corpus(bin_path, c, lvl_flag, args.jobs)
                rows.append(r)
            results[(arm_name, lvl_tag)] = rows
            tsv_p = os.path.join(args.out_dir, "matrices", f"corpora8-{arm_name}-{lvl_tag}.tsv")
            with open(tsv_p, "w", encoding="utf-8") as f:
                for r in rows:
                    eff = "-O0 (corpora.h appends -O0)" if r["appends_o0"] else lvl_flag
                    f.write(
                        f"{r['name']}\t{'OK' if r['ok'] else 'FAIL'}\trc={r['rc']}\tunits={r['units']}\tobjs={r['objs']}"
                        f"\tbytes={r['bytes']}\tsha256={r['sha256']}\teffective_level={eff}\n"
                    )

    corp_ok = True
    summary = [
        "# Trial D (D1v2 vs D0) 8-Corpora Functional Equivalence (SOURCE_DATE_EPOCH=1700000000)",
        "# Note: raddbg, radbin, and lnk append -O0 inside BUSTER_WF_CORPUS_RAD_FLAGS in corpora.h,",
        "# so their effective level is -O0 even during the outer -O2 sweep (NOT claimed as optimized equivalence).",
        "",
    ]
    for lvl_tag, lvl_flag in (("o0", "-O0"), ("o2", "-O2")):
        summary.append(f"## Level {lvl_flag}")
        for r0, r1, r0_o0 in zip(results[("d0", lvl_tag)], results[("d1v2", lvl_tag)], results[("d0", "o0")]):
            eq = r0["ok"] and r1["ok"] and r0["sha256"] == r1["sha256"] and r0["bytes"] == r1["bytes"]
            corp_ok = corp_ok and eq
            if lvl_tag == "o2":
                if r0["appends_o0"]:
                    eff_note = "effective=-O0 [corpora.h appends -O0; NOT optimized equivalence]"
                    if r0["sha256"] != r0_o0["sha256"]:
                        corp_ok = False
                        eff_note += " UNEXPECTED_DIFF_FROM_O0"
                else:
                    distinct = r0["sha256"] != r0_o0["sha256"]
                    corp_ok = corp_ok and distinct
                    eff_note = f"effective=-O2 [optimized; distinct_from_O0={distinct}, {r0_o0['bytes']}B->{r0['bytes']}B]"
            else:
                eff_note = "effective=-O0"
            summary.append(
                f"  {r0['name']:10s} units={r0['units']:4d} eq={eq} bytes={r0['bytes']:8d} sha256={r0['sha256'][:16]} {eff_note}"
            )
    summary.append(f"\n=== 8-CORPORA EQUIVALENCE (1,594 units x 2 levels): {'PASS' if corp_ok else 'FAIL'} ===")

    # 2. Cross-pad equality (SQLite3 + Shell across all 8 pads at -O0 and -O2)
    xpad_ok, xpad_lines = run_cross_pad_sqlite_shell(args.d0, args.d1v2_pads, args.inputs)
    summary.append("\n## Cross-Pad Equality (All 8 D1v2 Pads p0..p3696 vs D0 p0 on sqlite3.c AND shell.c at -O0 and -O2)")
    summary.extend(xpad_lines)
    summary.append(f"=== CROSS-PAD SQLITE3 + SHELL (-O0 & -O2): {'PASS' if xpad_ok else 'FAIL'} ===")

    with open(os.path.join(args.out_dir, "matrices", "corpora8-d0-vs-d1v2-summary.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(summary) + "\n")
    print("\n".join(summary))

    # 3. --opt-list, --opt-verify, SPMD, mixed fallback, runtime
    opt_ok, opt_lines = run_opt_spmd_mixed_runtime(args.d0, args.d1v2, args.clang, args.repo, args.inputs)
    with open(os.path.join(args.out_dir, "probes", "d1v2-opt-list-verify-fallback-spmd-run.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(opt_lines) + "\n")
    print("\n".join(opt_lines))

    sys.exit(0 if (corp_ok and xpad_ok and opt_ok) else 1)


if __name__ == "__main__":
    main()
