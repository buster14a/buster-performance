#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
"""Authoritative full-stream (#7192) verifier and full-precision indexer for buster#7195 8-pad sweeps.

Directly enforces the complete bench_sweep.c:wfs_read and wfs_clear protocol:
  - Byte-level NUL check, exact line termination, zero trailing lines after complete receipt.
  - Exact first block (4*copies), warmup round=0 (8*copies), sample rounds 1..R (8*copies*R)
    with full alternating-sets slot/label/prev/state/copy/prev_copy predecessor chain verification.
  - Exact closing receipt: complete sweep=<manifest_id> cell=<pX-corpus[-again]> copies=<2|4> order=alternating-sets rounds=<R>.
  - Exact early-stop bound verification (wfs_clear: copies==2, R in {13,15,17,19,21,23},
    upper < 1.0075, upper - ratio <= 0.005, ratio - lower <= 0.005).
  - Exact unrounded IEEE-754 threshold (1.01): first_q > 1.01 MUST have valid 4-set x 25 retest
    and retest decides; first_q <= 1.01 MUST NOT have a retest and first decides. Never infers
    1.01 or ties from rounded display strings; preserves true extrema including ties.
  - Reports BOTH deciding cell's own main-again/spread AND first-pass main-again/spread.
  - Validates manifest SHA-256 identity, all 16 binary hashes in bins16-sha256.txt, revisions,
    whitelist-only SOURCE_DATE_EPOCH=1700000000 controller receipt, sanitized clocks.tsv, and
    cross-checks shipped wf_bench report-final.txt.
"""
import argparse
import hashlib
import math
import re
import statistics
import sys
from pathlib import Path

PADS = ["0", "528", "1056", "1584", "2112", "2640", "3168", "3696"]
LABELS = ("main", "head", "head-again", "main-again")
ALL8 = ["sqlite3", "shell", "lua33", "musl1336", "ctest220", "raddbg", "radbin", "lnk"]
SQSH = ["sqlite3", "shell"]

WFS_ROUNDS = 25
WFS_MEDIAN = 13
WFS_COPIES = 2
WFS_COPIES_AGAIN = 4
WFS_LIMIT = 1.01
WFS_MARGIN = 0.0025
WFS_MAX_SHIFT = 0.005

TRIAL_A_META = [
    ("1-a4r-vs-a6", "A4R / A6", "cc-first in-process opt vs fresh cc (byte-equal, non-SPMD)", ALL8, False),
    ("2-a4-vs-a6", "A4 / A6", "opt-first w/ cc front vs fresh cc (byte-equal, non-SPMD, #7190)", ALL8, False),
    ("3-a4r-vs-a6_committed", "A4R / A6_committed", "cc-first in-process opt vs frozen committed cc (native ancestry, byte-equal, non-SPMD)", ALL8, False),
    ("4-a6-vs-a6_committed", "A6 / A6_committed", "fresh same-day layout vs committed layout (native ancestry, byte-equal)", SQSH, False),
    ("5-a5-vs-a6", "A5 / A6", "optimizer struct fields only vs fresh cc (byte-equal)", SQSH, False),
    ("6-a4r-vs-a5", "A4R / A5", "cc-first in-process opt vs struct-fields-only (byte-equal, non-SPMD)", SQSH, False),
    ("7-a2b-vs-a6", "A2b / A6", "cc-flags/layout opt w/ capture off vs fresh cc (byte-equal, non-SPMD)", SQSH, False),
    ("8-a1-vs-a6", "A1 / A6", "REAL unmodified forced-capture buster-opt -O0 (f52284f6477a) vs fresh cc (NON-BYTE-EQUAL DIAGNOSTIC ONLY)", SQSH, True),
]


def pair_order_sweep(position: int, repeat: int, alternating: bool) -> int:
    pair_index = position // repeat
    s = pair_index // 4
    place = pair_index % 4
    arm = (place ^ 2) if (alternating and (s & 1) != 0) else place
    return s * 4 + arm


def parse_u64_exact(s: str) -> int:
    if not s or not s.isdigit():
        raise ValueError(f"invalid unsigned int: {s!r}")
    return int(s)


def parse_kv(tok: str, key: str) -> str:
    prefix = key + "="
    if not tok.startswith(prefix):
        raise ValueError(f"expected {prefix}..., got {tok!r}")
    return tok[len(prefix):]


def median_u64(vals: list[int]) -> float:
    s = sorted(vals)
    n = len(s)
    mid = n // 2
    if n % 2 == 1:
        return float(s[mid])
    return 0.5 * (float(s[mid - 1]) + float(s[mid]))


def check_wfs_clear(samples_self: dict[tuple[int, int], list[int]], rounds: int) -> tuple[bool, float, float, float]:
    """Exact replica of bench_sweep.c:wfs_clear; returns (is_clear, upper, lower, ratio)."""
    if not (WFS_MEDIAN <= rounds < WFS_ROUNDS and rounds % 2 == 1):
        return False, math.nan, math.nan, math.nan
    low = [0.0, 0.0]
    now = [0.0, 0.0]
    high = [0.0, 0.0]
    for arm in range(4):
        is_head = 1 if arm in (1, 2) else 0
        for copy in range(WFS_COPIES):
            times = sorted(samples_self[(arm, copy)])
            assert len(times) == rounds
            low[is_head] += float(times[rounds - WFS_MEDIAN])
            now[is_head] += float(times[rounds // 2])
            high[is_head] += float(times[WFS_MEDIAN - 1])
    upper = high[1] / low[0]
    lower = low[1] / high[0]
    ratio = now[1] / now[0]
    ok = (upper < WFS_LIMIT - WFS_MARGIN) and (upper - ratio <= WFS_MAX_SHIFT) and (ratio - lower <= WFS_MAX_SHIFT)
    return ok, upper, lower, ratio


def verify_raw_cell_strict(raw_path: Path, expect_sweep_id: str, expect_cell: str, expect_copies: int) -> dict:
    """Strict full-stream #7192 alternating-sets validator matching bench_sweep.c:wfs_read."""
    raw_bytes = raw_path.read_bytes()
    if b"\x00" in raw_bytes:
        raise ValueError(f"{raw_path}: embedded NUL byte")
    if not raw_bytes or not raw_bytes.endswith(b"\n"):
        raise ValueError(f"{raw_path}: missing trailing newline or empty")
    lines = raw_bytes.decode("utf-8").split("\n")[:-1]

    if expect_copies not in (WFS_COPIES, WFS_COPIES_AGAIN):
        raise ValueError(f"invalid expect_copies={expect_copies}")
    units = 4 * expect_copies
    slots = 2 * units

    first_count = 0
    warmup_count = 0
    sample_count = 0
    complete = False
    rounds = 0
    receipt = ""
    samples_self: dict[tuple[int, int], list[int]] = {(a, c): [] for a in range(4) for c in range(expect_copies)}

    for lineno, line in enumerate(lines, start=1):
        if complete:
            raise ValueError(f"{raw_path}:{lineno}: trailing line after complete receipt")
        if not line:
            raise ValueError(f"{raw_path}:{lineno}: empty line")
        if line.startswith("first "):
            if warmup_count != 0 or sample_count != 0 or first_count >= units:
                raise ValueError(f"{raw_path}:{lineno}: unexpected first line (first={first_count}, warm={warmup_count}, samp={sample_count})")
            toks = line.split(" ")
            if len(toks) != 5 or toks[0] != "first":
                raise ValueError(f"{raw_path}:{lineno}: malformed first tokens")
            lbl = parse_kv(toks[1], "label")
            wns = parse_u64_exact(parse_kv(toks[2], "wall_ns"))
            _flt = parse_u64_exact(parse_kv(toks[3], "faults"))
            cpy = parse_u64_exact(parse_kv(toks[4], "copy"))
            if wns == 0 or cpy != first_count // 4 or lbl != LABELS[first_count % 4]:
                raise ValueError(f"{raw_path}:{lineno}: first order/value violation")
            first_count += 1
        elif line.startswith("warmup "):
            if sample_count != 0 or first_count != units or warmup_count >= slots:
                raise ValueError(f"{raw_path}:{lineno}: unexpected warmup line")
            toks = line.split(" ")
            if len(toks) != 11 or toks[0] != "warmup":
                raise ValueError(f"{raw_path}:{lineno}: malformed warmup tokens")
            rnd = parse_u64_exact(parse_kv(toks[1], "round"))
            slot = parse_u64_exact(parse_kv(toks[2], "slot"))
            lbl = parse_kv(toks[3], "label")
            prev = parse_kv(toks[4], "prev")
            state = parse_kv(toks[5], "state")
            wns = parse_u64_exact(parse_kv(toks[6], "wall_ns"))
            _flt = parse_u64_exact(parse_kv(toks[7], "faults"))
            _rss = parse_u64_exact(parse_kv(toks[8], "rss_kb"))
            cpy = parse_u64_exact(parse_kv(toks[9], "copy"))
            pcpy = parse_u64_exact(parse_kv(toks[10], "prev_copy"))
            unit_alt = pair_order_sweep(warmup_count, 2, True)
            prev_unit_alt = (units - 1) if warmup_count == 0 else pair_order_sweep(warmup_count - 1, 2, True)
            exp_state = "self" if (warmup_count % 2 != 0) else "other"
            if (rnd != 0 or slot != warmup_count or wns == 0 or cpy != unit_alt // 4 or pcpy != prev_unit_alt // 4 or
                    lbl != LABELS[unit_alt % 4] or prev != LABELS[prev_unit_alt % 4] or state != exp_state):
                raise ValueError(f"{raw_path}:{lineno}: warmup alternating-sets chain violation")
            warmup_count += 1
        elif line.startswith("sample "):
            if first_count != units or warmup_count != slots or sample_count >= WFS_ROUNDS * slots:
                raise ValueError(f"{raw_path}:{lineno}: unexpected sample line")
            toks = line.split(" ")
            if len(toks) != 11 or toks[0] != "sample":
                raise ValueError(f"{raw_path}:{lineno}: malformed sample tokens")
            rnd = parse_u64_exact(parse_kv(toks[1], "round"))
            slot = parse_u64_exact(parse_kv(toks[2], "slot"))
            lbl = parse_kv(toks[3], "label")
            prev = parse_kv(toks[4], "prev")
            state = parse_kv(toks[5], "state")
            wns = parse_u64_exact(parse_kv(toks[6], "wall_ns"))
            _flt = parse_u64_exact(parse_kv(toks[7], "faults"))
            _rss = parse_u64_exact(parse_kv(toks[8], "rss_kb"))
            cpy = parse_u64_exact(parse_kv(toks[9], "copy"))
            pcpy = parse_u64_exact(parse_kv(toks[10], "prev_copy"))
            exp_rnd = sample_count // slots + 1
            exp_slot = sample_count % slots
            self_flag = (sample_count % 2 != 0)
            exp_state = "self" if self_flag else "other"
            unit_alt = pair_order_sweep(exp_slot, 2, True)
            prev_slot_alt = (slots - 1) if exp_slot == 0 else (exp_slot - 1)
            prev_unit_alt = pair_order_sweep(prev_slot_alt, 2, True)
            arm_alt = unit_alt % 4
            if (rnd != exp_rnd or slot != exp_slot or wns == 0 or cpy != unit_alt // 4 or pcpy != prev_unit_alt // 4 or
                    lbl != LABELS[arm_alt] or prev != LABELS[prev_unit_alt % 4] or state != exp_state):
                raise ValueError(f"{raw_path}:{lineno}: sample alternating-sets predecessor chain violation")
            if self_flag:
                samples_self[(arm_alt, cpy)].append(wns)
            sample_count += 1
        else:
            if first_count != units or warmup_count != slots or sample_count == 0 or sample_count % slots != 0:
                raise ValueError(f"{raw_path}:{lineno}: incomplete stream before receipt (first={first_count}, warm={warmup_count}, samp={sample_count})")
            rounds = sample_count // slots
            exp_receipt = f"complete sweep={expect_sweep_id} cell={expect_cell} copies={expect_copies} order=alternating-sets rounds={rounds}"
            if line != exp_receipt:
                raise ValueError(f"{raw_path}:{lineno}: receipt mismatch: got={line!r} expect={exp_receipt!r}")
            receipt = line
            complete = True

    if not complete:
        raise ValueError(f"{raw_path}: missing complete receipt")

    short_upper = math.nan
    short_lower = math.nan
    if rounds != WFS_ROUNDS:
        if expect_copies != WFS_COPIES:
            raise ValueError(f"{raw_path}: short stop forbidden on retest copies={expect_copies} (rounds={rounds})")
        ok_clear, short_upper, short_lower, _ = check_wfs_clear(samples_self, rounds)
        if not ok_clear:
            raise ValueError(f"{raw_path}: INVALID short stop at rounds={rounds} (upper={short_upper:.16f}, lower={short_lower:.16f})")

    sums = [0.0, 0.0, 0.0, 0.0]
    slowest_main = 0.0
    fastest_main = 0.0
    for arm in range(4):
        is_main = arm in (0, 3)
        for copy in range(expect_copies):
            med = median_u64(samples_self[(arm, copy)])
            sums[arm] += med
            if is_main:
                if med > slowest_main:
                    slowest_main = med
                if fastest_main == 0.0 or med < fastest_main:
                    fastest_main = med
    ratio = (sums[1] + sums[2]) / (sums[0] + sums[3])
    control = sums[3] / sums[0]
    spread = slowest_main / fastest_main - 1.0
    return {
        "ratio": ratio,
        "control": control,
        "spread": spread,
        "copies": expect_copies,
        "rounds": rounds,
        "short_upper": short_upper,
        "short_lower": short_lower,
        "receipt": receipt,
    }


def parse_report_final(rep_path: Path) -> dict:
    txt = rep_path.read_text(encoding="utf-8")
    rc_m = re.search(r"^# key=\S+ utc=(\S+) rc=(\d+)", txt, re.M)
    utc = rc_m.group(1) if rc_m else "unknown"
    rc = int(rc_m.group(2)) if rc_m else -1
    man_m = re.search(r"`wf_bench --sweep`, `([0-9a-f]{16})`", txt)
    man_id = man_m.group(1) if man_m else "unknown"
    corpora_rows = {}
    retest_rows = {}
    in_main = False
    in_retest = False
    for ln in txt.splitlines():
        if ln.startswith("| corpus | p0 |"):
            in_main, in_retest = True, False
            continue
        if ln.startswith("| cell | ratio |"):
            in_main, in_retest = False, True
            continue
        if (in_main or in_retest) and ln.startswith("| ---"):
            continue
        if in_main:
            if not ln.startswith("| "):
                in_main = False
                continue
            cols = [c.strip() for c in ln.strip("|").split("|")]
            if len(cols) >= 13:
                corpora_rows[cols[0]] = {
                    "pads": cols[1:9], "mean": cols[9].replace("**", ""),
                    "slowest": cols[10], "ctrl": cols[11], "spread": cols[12],
                }
        elif in_retest:
            if not ln.startswith("| "):
                in_retest = False
                continue
            cols = [c.strip() for c in ln.strip("|").split("|")]
            if len(cols) >= 4:
                retest_rows[cols[0]] = {"ratio": cols[1], "ctrl": cols[2], "spread": cols[3]}
    return {"utc": utc, "rc": rc, "man_id": man_id, "corpora": corpora_rows, "retests": retest_rows}


def verify_sweep_dir(sdir: Path, key: str, expected_corpora: list[str], require_metadata: bool = True) -> dict:
    """Strictly verify one sweep directory end-to-end; raises ValueError on any violation."""
    man_p = sdir / "manifest"
    if not man_p.exists():
        raise ValueError(f"{key}: missing manifest")
    man_bytes = man_p.read_bytes()
    man_id = hashlib.sha256(man_bytes).hexdigest()[:16]
    man_lines = man_bytes.decode("utf-8").splitlines()
    hdr = man_lines[0].split()
    if hdr[0] == "sweep-v2":
        man_corpora = hdr[1].split(",")
        base_rev, head_rev = hdr[6], hdr[7]
    else:
        man_corpora = hdr[0].split(",")
        base_rev, head_rev = hdr[2], hdr[3]
    if man_corpora != expected_corpora:
        raise ValueError(f"{key}: manifest corpora {man_corpora} != expected {expected_corpora}")

    man_bins: dict[str, str] = {}
    for mln in man_lines[1:]:
        parts = mln.split()
        if len(parts) == 2 and parts[1].startswith(("base/", "head/")):
            if not re.fullmatch(r"[0-9a-f]{64}", parts[0]):
                raise ValueError(f"{key}: malformed 64-hex hash in manifest: {mln}")
            man_bins[parts[1]] = parts[0]

    rev_p = sdir / "revisions"
    if require_metadata:
        if not rev_p.exists():
            raise ValueError(f"{key}: missing revisions")
        rev_lines = rev_p.read_text(encoding="utf-8").strip().splitlines()
        if len(rev_lines) != 2 or rev_lines[0].split()[0] != base_rev or rev_lines[1].split()[0] != head_rev:
            raise ValueError(f"{key}: revisions file mismatch vs manifest")
        ep_p = sdir / "epoch-controller-receipt.txt"
        ep_txt = ep_p.read_text(encoding="utf-8") if ep_p.exists() else ""
        if "whitelist_epoch=SOURCE_DATE_EPOCH=1700000000" not in ep_txt:
            raise ValueError(f"{key}: missing or invalid SOURCE_DATE_EPOCH=1700000000 receipt")
        if "cmd=python3 -c" in ep_txt:
            raise ValueError(f"{key}: epoch-controller-receipt.txt contains uncleaned helper snippet")
        clk_p = sdir / "clocks.tsv"
        if not clk_p.exists():
            raise ValueError(f"{key}: missing sanitized clocks.tsv")
        clk_lines = [ln for ln in clk_p.read_text(encoding="utf-8").splitlines() if ln.strip()]
        if not clk_lines or any(not ln.startswith("sweep-clock-v2\t") or len(ln.split("\t")) != 8 for ln in clk_lines):
            raise ValueError(f"{key}: clocks.tsv must contain only 8-column sweep-clock-v2 rows")
        b16_p = sdir / "bins16-sha256.txt"
        if not b16_p.exists():
            raise ValueError(f"{key}: missing bins16-sha256.txt")
        b16_raw = b16_p.read_text(encoding="utf-8").splitlines()
        if not any(f"manifest_id={man_id}" in ln for ln in b16_raw if ln.startswith("#")):
            raise ValueError(f"{key}: bins16-sha256.txt header missing manifest_id={man_id}")
        b16_bins: dict[str, str] = {}
        for ln in b16_raw:
            if not ln.strip() or ln.startswith("#"):
                continue
            code = ln.split("#", 1)[0].strip()
            parts = code.split()
            if len(parts) != 2 or not re.fullmatch(r"[0-9a-f]{64}", parts[0]):
                raise ValueError(f"{key}: malformed entry in bins16-sha256.txt: {ln}")
            b16_bins[parts[1]] = parts[0]
        exp_keys = {f"{side}/p{p}/buster-cc" for side in ("base", "head") for p in PADS}
        if set(man_bins.keys()) != exp_keys:
            raise ValueError(f"{key}: manifest binary set incomplete ({len(man_bins)}/16)")
        if b16_bins != man_bins:
            diff_keys = sorted(k for k in exp_keys if b16_bins.get(k) != man_bins.get(k))
            raise ValueError(f"{key}: bins16-sha256.txt digest mismatch vs manifest on {diff_keys[:3]}")

    rep_p = sdir / "report-final.txt"
    rep = parse_report_final(rep_p) if rep_p.exists() else None
    if rep is not None and rep["man_id"] != man_id:
        raise ValueError(f"{key}: report manifest_id {rep['man_id']} != computed {man_id}")

    raw_dir = sdir / "results/raw"
    if not raw_dir.is_dir():
        raise ValueError(f"{key}: missing results/raw directory")

    cells = []
    expected_raw_names = set()
    init_n = 0
    ret_n = 0
    short_n = 0
    for c in expected_corpora:
        for pi, p in enumerate(PADS):
            cname = f"p{p}-{c}"
            f_init = raw_dir / f"{cname}.raw"
            if not f_init.exists():
                raise ValueError(f"{key}: missing required first raw cell {f_init.name}")
            expected_raw_names.add(f_init.name)
            init_n += 1
            d_init = verify_raw_cell_strict(f_init, man_id, cname, WFS_COPIES)
            if d_init["rounds"] < WFS_ROUNDS:
                short_n += 1

            f_ret = raw_dir / f"{cname}-again.raw"
            if d_init["ratio"] > WFS_LIMIT:
                if not f_ret.exists():
                    raise ValueError(
                        f"{key}: MISSING REQUIRED RETEST {f_ret.name} for first unrounded q={d_init['ratio']:.15f} > {WFS_LIMIT}"
                    )
                expected_raw_names.add(f_ret.name)
                ret_n += 1
                d_ret = verify_raw_cell_strict(f_ret, man_id, f"{cname}-again", WFS_COPIES_AGAIN)
                d_dec = d_ret
                retested = True
            else:
                if f_ret.exists():
                    raise ValueError(
                        f"{key}: UNEXPECTED RETEST {f_ret.name} present when first unrounded q={d_init['ratio']:.15f} <= {WFS_LIMIT}"
                    )
                d_ret = None
                d_dec = d_init
                retested = False

            # Cross-check against shipped report-final.txt if present
            if rep is not None:
                rep_val = rep["corpora"][c]["pads"][pi].split()[0]
                if rep_val != f"{d_dec['ratio']:.4f}":
                    raise ValueError(
                        f"{key}: report mismatch on {cname}: report={rep_val} vs exact={d_dec['ratio']:.15f}"
                    )
                if retested:
                    rkey = f"{c} at p{p}"
                    if rkey not in rep["retests"]:
                        raise ValueError(f"{key}: retest {rkey} missing from report-final.txt")
                    if rep["retests"][rkey]["ratio"] != f"{d_ret['ratio']:.4f}":
                        raise ValueError(f"{key}: retest ratio mismatch on {rkey}")
                    if rep["retests"][rkey]["ctrl"] != f"{d_ret['control']:.4f}":
                        raise ValueError(f"{key}: retest control mismatch on {rkey}")

            cells.append({
                "key": key, "corpus": c, "pad": p, "cell": cname,
                "first": d_init, "retest": d_ret, "deciding": d_dec,
                "retested": retested, "over": d_dec["ratio"] > WFS_LIMIT,
            })

    # Refuse stray/unexpected raw files
    actual_raw_names = {f.name for f in raw_dir.glob("*.raw")}
    extra = sorted(actual_raw_names - expected_raw_names)
    if extra:
        raise ValueError(f"{key}: unexpected extra raw file(s): {extra}")

    worst_val = max(x["deciding"]["ratio"] for x in cells)
    best_val = min(x["deciding"]["ratio"] for x in cells)
    worst_cells = [f"{x['corpus']}@p{x['pad']}" for x in cells if x["deciding"]["ratio"] == worst_val]
    best_cells = [f"{x['corpus']}@p{x['pad']}" for x in cells if x["deciding"]["ratio"] == best_val]
    computed_rc = 1 if worst_val > WFS_LIMIT else 0
    if rep is not None and rep["rc"] != computed_rc:
        raise ValueError(
            f"{key}: report exit code rc={rep['rc']} disagrees with computed unrounded decision rc={computed_rc} (worst={worst_val:.15f})"
        )

    clocks_p = sdir / "clocks.tsv"
    clocks_n = 0
    if clocks_p.exists():
        for ln in clocks_p.read_text(encoding="utf-8").splitlines():
            cols = ln.split("\t")
            if len(cols) != 8 or cols[0] != "sweep-clock-v2" or cols[1] != man_id:
                raise ValueError(f"{key}: invalid clocks.tsv row: {ln!r}")
            clocks_n += 1

    return {
        "key": key, "man_id": man_id, "base_rev": base_rev, "head_rev": head_rev,
        "corpora": expected_corpora, "cells": cells,
        "init_n": init_n, "ret_n": ret_n, "short_n": short_n,
        "worst_val": worst_val, "worst_cells": worst_cells,
        "best_val": best_val, "best_cells": best_cells,
        "over_n": sum(1 for x in cells if x["over"]),
        "computed_rc": computed_rc,
        "utc": rep["utc"] if rep else "local",
        "clocks_n": clocks_n,
        "report": rep,
    }


def write_outputs(root: Path, meta: list[tuple], title: str, scope_note: str):
    results = []
    tsv_lines = [
        "\t".join([
            "sweep_key", "pair", "manifest_id", "corpus", "pad",
            "first_q", "first_rounds", "short_upper_bound", "retested", "retest_q",
            "deciding_q", "decision",
            "deciding_main_again", "deciding_spread",
            "first_main_again", "first_spread",
        ])
    ]
    total_init = 0
    total_ret = 0
    total_short = 0
    for idx, (key, pair_lbl, desc, expected_corpora, is_diag_noneq) in enumerate(meta, start=1):
        sdir = root / key
        res = verify_sweep_dir(sdir, key, expected_corpora, require_metadata=True)
        res["idx"] = idx
        res["pair_lbl"] = pair_lbl
        res["desc"] = desc
        res["is_diag_noneq"] = is_diag_noneq
        results.append(res)
        total_init += res["init_n"]
        total_ret += res["ret_n"]
        total_short += res["short_n"]
        for x in res["cells"]:
            fi = x["first"]
            rt = x["retest"]
            dc = x["deciding"]
            sub_s = "n/a" if math.isnan(fi["short_upper"]) else f"{fi['short_upper']:.16f}"
            rt_s = "n/a" if rt is None else f"{rt['ratio']:.15f}"
            tsv_lines.append("\t".join([
                key, pair_lbl, res["man_id"], x["corpus"], f"p{x['pad']}",
                f"{fi['ratio']:.15f}", str(fi["rounds"]), sub_s,
                "1" if x["retested"] else "0", rt_s,
                f"{dc['ratio']:.15f}", "OVER" if x["over"] else "WITHIN",
                f"{dc['control']:.15f}", f"{dc['spread']:.15f}",
                f"{fi['control']:.15f}", f"{fi['spread']:.15f}",
            ]))

    (root / "all-cells-full-precision.tsv").write_text("\n".join(tsv_lines) + "\n", encoding="utf-8")

    out = [
        f"# {title}",
        "",
        scope_note,
        "",
        "## 1. Full-Precision Summary (`head / base`)",
        "",
        f"Every cell below was verified from raw `results/raw/*.raw` against the full `#7192` alternating-sets stream (`first`/`warmup`/`sample` slot/label/predecessor chain, `complete` receipt, `wfs_clear` early-stop bound, and unrounded `q > 1.01` retest policy) and cross-checked against shipped `wf_bench --sweep report` (`0` mismatches across `{total_init}` initial + `{total_ret}` retest = **`{total_init + total_ret}`** cells, `{total_short}` valid short stops). Exact values in `all-cells-full-precision.tsv` (15 decimal places, **computed before rounding**; full raw wall-ns integers preserved in archived `.raw` files) drive all counts, means, and extrema (preserving ties). Offline verification binds all 16 64-hex digests in `bins16-sha256.txt` against `manifest` verbatim (distinct from pre-send on-disk binary hashing and `p0` `known-arms-registry.tsv` verification performed by the build helper).",
        "",
        "| # | Key (`head / base`) | Manifest ID | Corpora | Initial + Retest (Short) | Overall Mean | Best Cell (full precision) | Worst Cell Final (full precision) | `q > 1.01` (Final) | Computed / Shipped Gate | Qualification |",
        "|---|---|---|---|---:|---:|---:|---:|---:|---|---|",
    ]

    details = []
    for res in results:
        key = res["key"]
        c_means = []
        by_c: dict[str, list[dict]] = {}
        for x in res["cells"]:
            by_c.setdefault(x["corpus"], []).append(x)
        for c in res["corpora"]:
            c_means.append(statistics.mean(x["deciding"]["ratio"] for x in by_c[c]))
        mean_all = statistics.mean(c_means)
        best_lbl = ",".join(res["best_cells"])
        worst_lbl = ",".join(res["worst_cells"])
        gate_s = f"`rc={res['computed_rc']}` (`{'WITHIN' if res['computed_rc']==0 else 'OVER'}` 1%; diagnostic only)"
        qual_s = "**DIAGNOSTIC ONLY (non-byte-equal)**" if res["is_diag_noneq"] else ("byte-equal (`WITHIN 1%`; NOT PR speed evidence)" if res["computed_rc"] == 0 else "byte-equal (`OVER 1%`)")
        out.append(
            f"| {res['idx']} | `{key}` (`{res['pair_lbl']}`) | `{res['man_id']}` | {len(res['corpora'])} | {res['init_n']} + {res['ret_n']} ({res['short_n']}) | **{mean_all:.6f}** | {res['best_val']:.12f} (`{best_lbl}`) | **{res['worst_val']:.12f}** (`{worst_lbl}`) | {res['over_n']}/{res['init_n']} | {gate_s} | {qual_s} |"
        )

        # Detailed per-sweep table including BOTH deciding control/spread (worst/max across deciding cells) and first-pass summary
        details.extend([
            f"## 2.{res['idx']} `{key}` — `{res['pair_lbl']}` (`manifest_id={res['man_id']}`, `rc={res['computed_rc']}`)",
            "",
            f"- **Description:** {res['desc']}",
            f"- **Completion UTC:** `{res['utc']}` | **Verified cells:** `{res['init_n']}` initial + `{res['ret_n']}` retests (`{res['short_n']}` valid short stops) | **Sanitized `sweep-clock-v2` rows:** `{res['clocks_n']}` (`{key}/clocks.tsv`) | **Whitelist `SOURCE_DATE_EPOCH=1700000000` receipt:** `{key}/epoch-controller-receipt.txt`.",
            f"- **Note on controls & spreads:** `deciding_ctrl` and `deciding_spread` below report the deciding pass (retest when retested, first when not) for the worst cell of each corpus alongside the corpus first-pass summary (`first_ctrl`/`first_spread` from `report-final.txt`); every individual cell's own deciding and first-pass control/spread is in `all-cells-full-precision.tsv`.",
            "",
            "| Corpus | `p0` | `p528` | `p1056` | `p1584` | `p2112` | `p2640` | `p3168` | `p3696` | Mean | Best (unrounded) | Worst (unrounded) | `q>1.01` | Worst-Cell Deciding Ctrl / Spread | First-Pass Corpus Ctrl / Spread |",
            "|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|",
        ])
        for c in res["corpora"]:
            c_cells = by_c[c]
            vals = [x["deciding"]["ratio"] for x in c_cells]
            c_max = max(vals)
            c_min = min(vals)
            w_cell = [x for x in c_cells if x["deciding"]["ratio"] == c_max][0]
            c_over = sum(1 for v in vals if v > WFS_LIMIT)
            pad_strs = []
            for x in c_cells:
                if x["retested"]:
                    pad_strs.append(f"{x['deciding']['ratio']:.4f} (1st {x['first']['ratio']:.4f})")
                elif x["first"]["rounds"] < WFS_ROUNDS:
                    pad_strs.append(f"{x['deciding']['ratio']:.4f} ({x['first']['rounds']}r)")
                else:
                    pad_strs.append(f"{x['deciding']['ratio']:.4f}")
            rep_c = res["report"]["corpora"][c] if res["report"] else {"ctrl": "n/a", "spread": "n/a"}
            dec_cs = f"{w_cell['deciding']['control']:.4f} / {w_cell['deciding']['spread']*100:.2f}%"
            details.append(
                f"| `{c}` | " + " | ".join(pad_strs) +
                f" | **{statistics.mean(vals):.6f}** | {c_min:.9f} | **{c_max:.9f}** | {c_over}/8 | {dec_cs} | {rep_c['ctrl']} / {rep_c['spread']} |"
            )
        # Boundary cells near 1.01 + short-stop bounds
        boundary = [
            f"`{x['corpus']}@p{x['pad']}`: dec={x['deciding']['ratio']:.15f} ({'OVER' if x['over'] else 'WITHIN'}), first={x['first']['ratio']:.15f}"
            for x in res["cells"] if abs(x["deciding"]["ratio"] - WFS_LIMIT) < 0.0002
        ]
        if boundary:
            details.append("")
            details.append("- **Unrounded `~1.0100` boundary cells:** " + "; ".join(boundary))
        shorts = [
            f"`{x['corpus']}@p{x['pad']}`: {x['first']['rounds']}r q={x['first']['ratio']:.15f} upper={x['first']['short_upper']:.16f}"
            for x in res["cells"] if x["first"]["rounds"] < WFS_ROUNDS
        ]
        if shorts and len(shorts) <= 4:
            details.append("- **Valid short stops (`wfs_clear`):** " + "; ".join(shorts))
        elif shorts:
            max_u = max(x["first"]["short_upper"] for x in res["cells"] if x["first"]["rounds"] < WFS_ROUNDS)
            details.append(f"- **Valid short stops (`wfs_clear`):** `{len(shorts)}` cells (max exact upper bound = `{max_u:.16f} < 1.0075`).")
        details.append("")

    # For Trial A specifically, record exact A4 minus A4R corpus-mean span without overgeneralizing
    if any(r["key"] == "1-a4r-vs-a6" for r in results) and any(r["key"] == "2-a4-vs-a6" for r in results):
        r1 = [r for r in results if r["key"] == "1-a4r-vs-a6"][0]
        r2 = [r for r in results if r["key"] == "2-a4-vs-a6"][0]
        m1 = {c: statistics.mean(x["deciding"]["ratio"] for x in r1["cells"] if x["corpus"] == c) for c in ALL8}
        m2 = {c: statistics.mean(x["deciding"]["ratio"] for x in r2["cells"] if x["corpus"] == c) for c in ALL8}
        diffs_pp = [(c, (m2[c] - m1[c]) * 100.0) for c in ALL8]
        mn_c, mn_v = min(diffs_pp, key=lambda t: t[1])
        mx_c, mx_v = max(diffs_pp, key=lambda t: t[1])
        out.extend([
            "",
            f"**`A4 / A6` minus `A4R / A6` corpus-mean differences (separate means vs worst; NOT claimed as pure entry cost):** span **`{mn_v:+.3f}` pp (`{mn_c}`)** through **`{mx_v:+.3f}` pp (`{mx_c}`)** (`" + ", ".join(f"{c}: {v:+.3f} pp" for c, v in diffs_pp) + "`).",
        ])

    out.extend(["", "---", ""] + details)
    if any(r["key"] == "1-a4r-vs-a6" for r in results):
        out.extend([
            "---",
            "",
            "## 3. Verification, Provenance, Object Equivalence & Restoration",
            "",
            "### 3.1 Object, Status, and Output Equivalence Proofs",
            "- **Known BEFORE timing (preflight):** Pad-0 (`p0`) binaries of all 7 Trial A arms (`A6`, `A6_committed`, `A4R`, `A4`, `A5`, `A2b`, `A1`) were verified during Trial A preparation and Pad-0 PMU preflight/postflight (`counts-live`), and all `16` binary SHA-256s per sweep were recorded in each sweep's `manifest` and cross-checked against `p0` of `known-arms-registry.tsv` before `--sweep send`.",
            "- **Checked AFTER timing (all-pad & target-host corroboration — NOT claimed as preflight):**",
            "  - **All 56 deduplicated padded binaries covering all 128 sweep slots (`object-equivalence-all-pads.txt`):** Verified on `minipc` with `check_sweep_corpora.c` (compiled directly against frozen `src/buster/tools/dev/corpora.h`, matching `bench_corpora.c:wfb_corpora_side_command` argv order verbatim with trailing `-O0` and `SOURCE_DATE_EPOCH=1700000000`, checking `wf_corpora_check` input hashes, `rc=0`, regular non-empty ELF objects (`\\x7fELF` magic), exact unit counts, aggregate object manifest SHA-256, `stdout=0B`, `stderr=0B`, plus 3 negative fault controls + 1 positive control). Sweeps `1–7` are **`100%` byte-equal across all pads and timed corpora** (`64/64`, `64/64`, `64/64`, `16/16`, `16/16`, `16/16`, `16/16`). Sweep `8` (`A1/A6`) differs on `16/16` cells as expected for real unmodified forced-capture `A1` (`+32 B` on `sqlite3.o` and `shell.o`) and is explicitly marked **DIAGNOSTIC ONLY (non-byte-equal)**.",
            "  - **Target-host `benchpress` `p0` corroboration (`object-equivalence-benchpress-p0.txt`):** Single short `exclusive.sh` hold (`2027-01-01T02:36:24Z`) running `check_sweep_corpora` on the actual uploaded `p0` sweep binaries against the exact uploaded `neon-7195-sweep-09209ea28420b0fd/wavefront-inputs` and target-host machine headers (`85` `ctest220`, `136` `lua33`, `157` `sqlite3`, `161` `shell`, `346` `radbin`/`lnk`, `405` `raddbg`, and `0` system headers on `musl1336` via `-nostdinc`) at `SOURCE_DATE_EPOCH=1700000000` and `-O0`. All 4 eight-corpus arms (`A6`, `A4R`, `A4`, `A6_committed`) produced bit-for-bit identical object manifests across all 8 corpora (`sqlite3..lnk`), `A5` and `A2b` matched `A6` bit-for-bit on `sqlite3,shell`, and `A1` produced the exact expected distinct forced-capture objects (`+32 B` on `sqlite3.o`, `+16 B` on `shell.o`).",
            "",
            "### 3.2 `SOURCE_DATE_EPOCH=1700000000` Transmission Proof",
            "- Every sweep used the reviewed Trial A `wf_bench_trial_a` glue (`SHA-256: d8091db71a00da93607c36658aa93ccf81f8f2a838e15e2ce776bfb3dd8dd828`), which prefixes the remote controller launch with `SOURCE_DATE_EPOCH=1700000000 setsid nohup ./wf_bench ... run .` without altering timing, thresholds, or `#7192` scheduling.",
            "- Whitelist-only `/proc/<pid>/environ` receipts (`<sweep>/epoch-controller-receipt.txt`, reading ONLY `SOURCE_DATE_EPOCH=...` for PIDs whose `/proc/<pid>/cwd` matches the active sweep directory; zero unrelated env or sessions captured; local `$HOME` prefix redacted on publication):",
            "  - **Sweep 1 (`09209ea28420b0fd`):** captured on controller `./wf_bench --sweep --clocks run .`, `exclusive.sh`, and `flock 9` immediately after upload while waiting on the lock.",
            "  - **Sweeps 2–8 (`91c4f14681e8188a` .. `80137a274c0a1f75`):** captured across the complete live process chain from `./wf_bench --sweep --clocks run .` -> `exclusive.sh` -> `--line serve` -> `--sweep <turn> hold` -> `--sweep time complete ...`, confirming `SOURCE_DATE_EPOCH=1700000000` reached `--sweep time`.",
            "",
            "### 3.3 Exact Signed Sibling-Branch Restoration Recipe (`branch-ancestry-and-dco-receipt.txt`)",
            "- All comparisons freeze upstream `buster` at `f52284f6477a5f5e152c898d10e7bf29f80410f1` (tree `ee0e46f44f4734fb1315e51768bea11fe3b11a1f`).",
            "- Sweeps `3` (`A4R / A6_committed`) and `4` (`A6 / A6_committed`) use **native ancestry** directly over `f52284f6477a` (`git merge-base == f52284f6477a`).",
            "- Because `wfs_change_ex` computes `git merge-base` between `BUSTER_SWEEP_BASE` and `head`, sibling arms (`A6`, `A5`, `A4R`, `A4`, `A2b`, `A1`) cannot name each other directly as `BUSTER_SWEEP_BASE` without falling back to `f52284f6477a`. For Sweeps `1, 2, 5, 6, 7, 8`, we built isolated local signed child commits whose parent is the exact intended base and whose Git tree SHA matches the immutable head arm bit-for-bit (`EXACT_MATCH=1`, audited with `build/dco audit --base <base> --head <child>`):",
            "  ```sh",
            "  # Parameterized restoration in an isolated disposable clone of f52284f6477a with Trial A arm branches applied:",
            "  #   sh .githooks/enable-sign-off.sh --maintainer-session",
            "  #   git checkout -B \"sweep-a/<name>\" \"<base_ref>\"",
            "  #   git diff --binary --full-index \"<base_ref>\" \"<head_ref>\" | git apply --index",
            "  #   git commit -m \"sweep-a/<name>: exact <HEAD_ARM> tree on <BASE_ARM> parent for #7195\"",
            "  #   test \"$(git merge-base <base_ref> sweep-a/<name>)\" = \"$(git rev-parse <base_ref>^{commit})\"",
            "  #   test \"$(git rev-parse sweep-a/<name>^{tree})\" = \"$(git rev-parse <head_ref>^{tree})\"",
            "  #   \"$BUSTER_REPO/build/dco\" audit --base \"<base_ref>\" --head \"sweep-a/<name>\"",
            "  ```",
            "- Every exact commit SHA, tree SHA, merge-base check, and `build/dco audit` transcript is preserved in `branch-ancestry-and-dco-receipt.txt`.",
            "",
            "### 3.4 Offline Fault Controls (`test_sweeps_index_faults.py`, `fault-controls-proof.txt`)",
            "- Replayable offline verification on synthetic throwaway directories (zero fake data in real evidence):",
            "  - `F1a`: exact `101004000 / 100000000 = 1.01004` (prints `1.0100`) -> classified **OVER** (`rc=1`, retest required).",
            "  - `F1b`: exact `101000000 / 100000000 = 1.010000000` (prints `1.0100`) -> classified **WITHIN** (`rc=0`, no retest).",
            "  - `F2`: missing required retest raw while stale `report-final.txt` still claims pass -> **REFUSED**.",
            "  - `F3a`: corrupted `#7192` alternating-sets predecessor chain -> **REFUSED**.",
            "  - `F3b`: invalid short-stop round count failing `wfs_clear` bound -> **REFUSED**.",
            "  - `F3c`: mismatched manifest identity in `complete` receipt -> **REFUSED**.",
            "  - Real Sweep 3 anchor check: `p0-raddbg-again` `deciding_q=1.009998913438161` (`WITHIN`, prints `1.0100`); `p0-musl1336` `15r` valid short stop (`upper_bound=1.0048159525877642 < 1.0075`).",
            "",
            "### 3.5 Parameterized Replay Commands",
            "- **Re-verify all 498 raw cells after restoring archived `.raw` files from Git history (`ARCHIVED.tsv`):**",
            "  ```sh",
            "  # Equivalent replay (substitute <SWEEPS_A_DIR> with local path containing restored results/raw/*.raw):",
            "  python3 \"<SWEEPS_A_DIR>/test_sweeps_index_faults.py\" --sweeps-dir \"<SWEEPS_A_DIR>\"",
            "  python3 \"<SWEEPS_A_DIR>/build_sweeps_index.py\" --root \"<SWEEPS_A_DIR>\"",
            "  ```",
            "- **Re-compile & run all-pad object equivalence corroborator (requires frozen `f52284f6477a` `src/buster/tools/dev/` and pinned `wavefront-inputs`):**",
            "  ```sh",
            "  clang -O2 -I\"<BUSTER_REPO>/src/buster/tools/dev\" \"<SWEEPS_A_DIR>/check_sweep_corpora.c\" -o /tmp/check_sweep_corpora",
            "  python3 \"<SWEEPS_A_DIR>/verify_trial_a_objects.py\" --sweeps-dir \"<SWEEPS_A_DIR>\" --checker /tmp/check_sweep_corpora --inputs \"<WAVEFRONT_INPUTS>\" --out /tmp/obj-corrob.txt --jobs 4",
            "  ```",
        ])
    (root / "INDEX.md").write_text("\n".join(out) + "\n", encoding="utf-8")
    print(f"VERIFIED & WROTE {root / 'INDEX.md'} + all-cells-full-precision.tsv | {total_init} initial + {total_ret} retests = {total_init + total_ret} cells ({total_short} short stops), 0 mismatches!")


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--root", type=Path, default=Path(__file__).resolve().parent)
    ap.add_argument("--mode", choices=["trial-a"], default="trial-a")
    args = ap.parse_args()
    scope = (
        "> **STATUS:** Eight ordered Trial A comparisons on `benchpress` (AMD Ryzen 7 9700X, CPU 2, standard `.wf-turns` comparison line, CI first, `BUSTER_SWEEP_LOCK` unset, `SOURCE_DATE_EPOCH=1700000000`, `#7192` `order=alternating-sets`).\n"
        "> **No PR speed qualification:** All eight comparisons are diagnostic research trials for `#7195` (not PR merge-queue speed evidence, even where `rc=0`).\n"
        "> **Comparison #8 (`8-a1-vs-a6`) is DIAGNOSTIC ONLY (explicitly non-byte-equal real forced capture on frozen `f52284f6477a`, per David's 31 Dec 21:52 UTC ruling).**"
    )
    write_outputs(args.root, TRIAL_A_META, "Trial #7195 — Phase A Eight-Placement Sweeps (`sweeps-a/`)", scope)
    return 0


if __name__ == "__main__":
    sys.exit(main())
