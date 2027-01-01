#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
"""#7187 adaptation of the #7195 unbatched output and stack verifier."""

import argparse
import concurrent.futures
import hashlib
import os
import stat
import struct
import subprocess
import sys
import tempfile
import time
from pathlib import Path

EXPECT_INPUTS_SHA = "c3d04e616b1d58df0405747eadf43afbac9982c21dbe06a11bbaa72961e8e948"
EXPECT_TINY_SHA = "7c725f30854a46033dd94f728ac6b08caf10845993cd3ed48e40079cdb0a76a6"
EXPECT_TINY_OBJ_SHA = "1321aaf3caad1bd13acde410f0a8aeea3b3dbe4b13aa1d5a0891d909544fef38"
EXPECT_CTEST_AGG_SHA = "de8d12cdbe9ba36111888e9ea6f49b2d07fdd9ad04b8215ce8b77193034e80c4"
EXPECT_CTEST_SUM_BYTES = 460808
EXPECT_LAST_OBJ_SHA = "35ad35d02d8c9f953e1d6e0b4908a5e242bb4fa9d8832000847e85c35c6769b4"

PADS = ["0", "528", "1056", "1584", "2112", "2640", "3168", "3696"]
OPTIONS = {"no": [], "00": ["-O0"], "02": ["-O2"], "E2": ["--wf-opt", "-O2"]}
PADDING = {"no": ("2", "40"), "00": ("2", "40"), "02": ("2", "49"), "E2": ("1", "40")}


def sha256_file(p: Path) -> str:
    h = hashlib.sha256()
    with p.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def is_valid_elf64_rel(p: Path) -> tuple[bool, int]:
    st = os.lstat(p)
    if not stat.S_ISREG(st.st_mode) or st.st_size < 64:
        return False, 0
    hdr = p.read_bytes()[:20]
    if hdr[:4] != b"\x7fELF" or hdr[4] != 2 or hdr[5] != 1:
        return False, st.st_size
    e_type, e_mach = struct.unpack("<HH", hdr[16:20])
    return (e_type == 1 and e_mach == 62), st.st_size


def verify_one_binary(arm: str, pad: str, pfx: str, bpath: Path, ctest_files: list[Path], tiny_c: Path) -> dict:
    env = {"PATH": "/usr/bin:/bin", "LC_ALL": "C", "SOURCE_DATE_EPOCH": "1700000000"}
    with tempfile.TemporaryDirectory(prefix=f"tc_pf_{arm}_p{pad}_") as td:
        tdp = Path(td)
        # 1. tiny_int_x.c (`-c`, selected mode)
        tiny_o = tdp / "tiny.o"
        cmd_t = [str(bpath)] + OPTIONS[pfx] + ["-c", str(tiny_c), "-o", str(tiny_o)]
        cp_t = subprocess.run(cmd_t, env=env, capture_output=True)
        if cp_t.returncode != 0 or cp_t.stdout or cp_t.stderr:
            raise RuntimeError(f"{arm}@p{pad} tiny failed: rc={cp_t.returncode} err={cp_t.stderr!r}")
        ok_t, sz_t = is_valid_elf64_rel(tiny_o)
        if not ok_t:
            raise RuntimeError(f"{arm}@p{pad} tiny invalid ELF")
        sha_t = sha256_file(tiny_o)

        # 2. All 220 distinct ctest220 units unbatched (`-w -c`, selected mode)
        agg = hashlib.sha256()
        sum_bytes = 0
        last_sha = ""
        obj_p = tdp / "unit.o"
        for i, src in enumerate(ctest_files):
            if obj_p.exists():
                obj_p.unlink()
            cmd_c = [str(bpath)] + OPTIONS[pfx] + ["-w", "-c", str(src), "-o", str(obj_p)]
            cp_c = subprocess.run(cmd_c, env=env, capture_output=True)
            if cp_c.returncode != 0 or cp_c.stdout or cp_c.stderr:
                raise RuntimeError(f"{arm}@p{pad} ctest220 unit {src.name} failed: rc={cp_c.returncode} err={cp_c.stderr!r}")
            ok_c, sz_c = is_valid_elf64_rel(obj_p)
            if not ok_c:
                raise RuntimeError(f"{arm}@p{pad} ctest220 unit {src.name} invalid ELF")
            ush = sha256_file(obj_p)
            sum_bytes += sz_c
            agg.update(f"{src.name}\t{sz_c}\t{ush}\n".encode())
            if i == len(ctest_files) - 1:
                last_sha = ush
        return {
            "arm": arm, "pad": pad, "tiny_bytes": sz_t, "tiny_sha": sha_t,
            "ctest_units": len(ctest_files), "ctest_bytes": sum_bytes,
            "ctest_agg_sha": agg.hexdigest(), "last_sha": last_sha,
        }


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--phase", required=True)
    ap.add_argument("--manifest", type=Path, required=True)
    ap.add_argument("--bins-root", type=Path, required=True, help="Directory with <arm>/p<pad> binaries (or paths in manifest)")
    ap.add_argument("--list", type=Path, required=True)
    ap.add_argument("--expect-list-sha", required=True)
    ap.add_argument("--tiny", type=Path, required=True)
    ap.add_argument("--launcher", type=Path, required=True)
    ap.add_argument("--out", type=Path, required=True)
    ap.add_argument("--jobs", type=int, default=4)
    args = ap.parse_args()

    t0 = time.monotonic()
    # 1. Verify pinned list & all 220 inputs + tiny_int_x.c
    list_sha = sha256_file(args.list)
    assert list_sha == args.expect_list_sha, f"list sha mismatch: {list_sha} != {args.expect_list_sha}"
    lines = [ln.strip() for ln in args.list.read_text(encoding="utf-8").splitlines() if ln.strip()]
    assert len(lines) == 220 and lines == sorted(set(lines)) and len({os.path.basename(x) for x in lines}) == 220
    h_in = hashlib.sha256()
    ctest_files = []
    for ln in lines:
        p = Path(ln)
        assert p.is_absolute() and ln.endswith(".c") and p.is_file() and p.stat().st_size > 0
        raw = p.read_bytes()
        h_in.update(f"{p.name}\t{len(raw)}\n".encode())
        h_in.update(raw)
        ctest_files.append(p)
    assert h_in.hexdigest() == EXPECT_INPUTS_SHA, f"inputs content sha mismatch: {h_in.hexdigest()}"
    assert sha256_file(args.tiny) == EXPECT_TINY_SHA, "tiny_int_x.c sha mismatch"

    # 2. Load 16-binary manifest & verify every binary SHA-256 on disk
    entries = []
    for ln in args.manifest.read_text(encoding="utf-8").splitlines():
        if not ln.strip() or ln.startswith("#"):
            continue
        arm, pad, pfx, exp_sz, exp_sha, rel_or_abs = ln.split("\t")
        bpath = Path(rel_or_abs) if Path(rel_or_abs).is_absolute() else (args.bins_root / rel_or_abs)
        assert bpath.is_file(), f"missing binary {bpath}"
        got_sha = sha256_file(bpath)
        got_sz = bpath.stat().st_size
        assert got_sha == exp_sha and got_sz == int(exp_sz), f"{arm}@p{pad} SHA/size mismatch: got {got_sha} ({got_sz}) != {exp_sha} ({exp_sz})"
        entries.append((arm, pad, pfx, bpath, exp_sha))
    arms = list(dict.fromkeys((a, f) for a, _, f, _, _ in entries))
    assert len(arms) == 2 and len(entries) == 16 and len({a for a, _ in arms}) == 2
    assert {(a, p, f) for a, p, f, _, _ in entries} == {(a, p, f) for a, f in arms for p in PADS}
    assert [f for _, f in arms] in (["00", "00"], ["02", "E2"], ["E2", "E2"], ["02", "02"], ["no", "no"])

    # 3. Exhaustive unbatched compilation across all 16 binaries
    results = {}
    with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as ex:
        futs = {ex.submit(verify_one_binary, arm, pad, pfx, bp, ctest_files, args.tiny): (arm, pad) for arm, pad, pfx, bp, _ in entries}
        for fut in concurrent.futures.as_completed(futs):
            k = futs[fut]
            results[k] = fut.result()

    # The unmodified reference at p0 supplies the hash at the selected level.
    reference = results[(arms[0][0], "0")]
    if arms[0][1] in ("00", "no"):
        assert reference["ctest_agg_sha"] == EXPECT_CTEST_AGG_SHA and reference["ctest_bytes"] == EXPECT_CTEST_SUM_BYTES
        assert reference["last_sha"] == EXPECT_LAST_OBJ_SHA
    else:
        assert reference["ctest_agg_sha"] != EXPECT_CTEST_AGG_SHA

    for arm, pad, pfx, bp, bsha in entries:
        r = results[(arm, pad)]
        assert r["tiny_bytes"] == 1024 and r["tiny_sha"] == EXPECT_TINY_OBJ_SHA, f"{arm}@p{pad} tiny mismatch: {r}"
        assert r["ctest_units"] == 220 and r["ctest_bytes"] == reference["ctest_bytes"] and r["ctest_agg_sha"] == reference["ctest_agg_sha"], f"{arm}@p{pad} ctest220 mismatch: {r}"
        assert r["last_sha"] == reference["last_sha"], f"{arm}@p{pad} 00220.o mismatch: {r}"

    # 4. Non-timed launcher stack parity + --keep-last + RUSAGE_SELF / RUSAGE_CHILDREN controls on p0 of all 2 arms
    env_l = {"PATH": "/usr/bin:/bin", "LC_ALL": "C", "SOURCE_DATE_EPOCH": "1700000000"}
    launcher_logs = []
    seen_stack = set()
    with tempfile.TemporaryDirectory(prefix="tc_lctrl_") as td:
        tdp = Path(td)
        # Stage equal-length binary paths /tmp/.../u00..u03 so exec_path length matches timed uNN!
        for idx, (arm, pfx) in enumerate(arms):
            bp_orig = next(e[3] for e in entries if e[0] == arm and e[1] == "0")
            u_bin = tdp / f"u{idx:02d}"
            u_bin.write_bytes(bp_orig.read_bytes())
            u_bin.chmod(0o755)
            out_o = tdp / f"last_{idx:02d}.o"
            pp, pb = PADDING[pfx]
            cmd = [
                str(args.launcher.resolve()), "--bin", str(u_bin), "--list", str(args.list.resolve()),
                "--expect-list-sha256", list_sha, "--expect-count", "220",
                "--out", str(out_o), "--prefix", pfx,
                "--pad-ptrs", pp, "--pad-bytes", pb,
                "--keep-last", "--verify", "--report-rusage",
            ]
            cp = subprocess.run(cmd, env=env_l, capture_output=True, text=True)
            assert cp.returncode == 0, f"launcher control failed on {arm}: {cp.stderr}"
            ok_l, sz_l = is_valid_elf64_rel(out_o)
            assert ok_l and sha256_file(out_o) == reference["last_sha"], f"launcher --keep-last ELF mismatch on {arm}"
            out_o.unlink()
            assert cp.stderr.count("VERIFY_START") == 1 and cp.stderr.count("VERIFY_DONE spawned_processes=220 ") == 1
            for ln in cp.stderr.splitlines():
                if ln.startswith("VERIFY_START"):
                    sp = [tok for tok in ln.split() if tok.startswith("stack_ptrs=")][0]
                    sb = [tok for tok in ln.split() if tok.startswith("stack_bytes=")][0]
                    seen_stack.add((sp, sb))
            launcher_logs.append(f"### {arm}@p0 (prefix={pfx} pad_ptrs={pp} pad_bytes={pb}) --keep-last=OK({sz_l}B, sha={reference['last_sha'][:16]}...)")
            launcher_logs.extend("  " + ln for ln in cp.stderr.strip().splitlines())
    assert len(seen_stack) == 1, f"CHILD STACK PARITY FAILED across arms: {seen_stack}"

    dt = time.monotonic() - t0
    out_lines = [
        f"# Trial C (#7187) Exhaustive 16-Binary All-8-Pad {args.phase.upper()} Report",
        f"# utc={time.strftime('%Y-%m-%dT%H:%M:%SZ', time.gmtime())} dur_s={dt:.2f} jobs={args.jobs}",
        f"# launcher={args.launcher.name} sha256={sha256_file(args.launcher)}",
        f"# list={args.list.name} sha256={list_sha} inputs_content_sha256={EXPECT_INPUTS_SHA}",
        f"# tiny={args.tiny.name} sha256={EXPECT_TINY_SHA}",
        f"# exact_child_stack_parity={sorted(seen_stack)[0]} (identical across all 2 arms)",
        "",
        "## All 16 Padded Binaries x (tiny_int_x.c + 220 Unbatched ctest220 Units = 3,536 Compiles)",
        "arm\tpad\tprefix\tbin_sha256\ttiny_bytes\ttiny_obj_sha256\tctest_units\tctest_sum_bytes\tctest_agg_sha256\tlast_00220_sha256",
    ]
    for arm, pad, pfx, bp, bsha in entries:
        r = results[(arm, pad)]
        out_lines.append(
            f"{arm}\tp{pad}\t{pfx}\t{bsha}\t{r['tiny_bytes']}\t{r['tiny_sha']}\t"
            f"{r['ctest_units']}\t{r['ctest_bytes']}\t{r['ctest_agg_sha']}\t{r['last_sha']}"
        )
    out_lines += [
        "",
        "## Representative Non-Timed Launcher Controls (VERIFY + --keep-last + RUSAGE_SELF/RUSAGE_CHILDREN)",
        *launcher_logs,
        "",
        f"TRIAL_C_16BIN_{args.phase.upper()}_PASS: {len(results)}/{len(entries)} binaries verified (3,536/3,536 exact ELF objects, stack parity exact)",
    ]
    args.out.write_text("\n".join(out_lines) + "\n", encoding="utf-8")
    print(f"TRIAL_C_16BIN_{args.phase.upper()}_PASS in {dt:.1f}s -> {args.out} | stack_parity={sorted(seen_stack)[0]}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
