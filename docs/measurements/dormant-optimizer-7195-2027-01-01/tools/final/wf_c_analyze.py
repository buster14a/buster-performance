#!/usr/bin/env python3
# SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
# Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
"""Authoritative Trial C (#7195) --both-orders raw verifier, exact integer boundary evaluator,
copy-directory identity verifier, and stock wf_bench --read-raw cross-checker.

Zero edits to timing algorithms; strictly matches src/buster/tools/dev/bench.c:wfb_both_orders_read_raw_stream
and computes exact arbitrary-precision integer products PB * 100^(4N) > PA * 101^(4N) on odd-R per-file
after-self wall medians alongside between-files and between-rounds 95% Student-t CIs (wall and cycles)
and per-side wall, whole/user/kernel cycles, and page-fault deltas.
"""
import hashlib
import math
import os
import re
import stat
import subprocess
from pathlib import Path

BOTH_ARMS = ("A1", "B1", "B2", "A2")
ARM_IDX = {a: i for i, a in enumerate(BOTH_ARMS)}

# Exact two-sided 95% Student-t critical values matching src/buster/tools/dev/bench.c:wfb_student_t975
T975 = {
    1: 12.706204736432095,
    2: 4.302652729911275,
    3: 3.182446305284263,
    4: 2.7764451051977987,
    5: 2.5705818366147395,
    6: 2.4469118487916806,
    7: 2.3646242510102993,
    8: 2.3060041350333704,
    9: 2.2621571627409915,
    10: 2.2281388519649385,
    11: 2.200985160082949,
    12: 2.1788128296634177,
    13: 2.1603686564610127,
    14: 2.1447866879169273,
    15: 2.131449545559323,
    16: 2.1199052992210112,
    17: 2.1098155778331806,
    18: 2.10092204024096,
    19: 2.093024054408263,
    20: 2.0859634472658364,
    24: 2.0638985616280205,
}


def sha256_file(p: Path) -> str:
    h = hashlib.sha256()
    with p.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def verify_copy_dir_identities(
    copy_dir: Path,
    sets: int,
    sha_a: str,
    sha_b: str,
    arm_a: str,
    arm_b: str,
) -> list[dict]:
    """Strictly verify 4*sets independent non-aliased executable copies u00..u{4N-1} in copy_dir.

    Unit mapping from src/buster/tools/dev/bench.c:1705,1777:
      unit = copy * 4 + arm   (arm 0=A1, 1=B1, 2=B2, 3=A2)
      A1 (arm 0) and A2 (arm 3) MUST match sha_a; B1 (arm 1) and B2 (arm 2) MUST match sha_b.
    Raises ValueError on any missing/extra file, symlink, hardlink/shared inode, or SHA-256 mismatch.
    """
    if not copy_dir.is_dir():
        raise ValueError(f"copy_dir does not exist: {copy_dir}")
    if arm_a != arm_b and sha_a == sha_b:
        raise ValueError(f"distinct arms {arm_a} vs {arm_b} have identical expected SHA-256 {sha_a}")
    want_n = 4 * sets
    want_names = {f"u{u:02d}" for u in range(want_n)}
    actual_names = {p.name for p in copy_dir.iterdir()}
    if actual_names != want_names:
        raise ValueError(f"copy_dir entries mismatch: got {sorted(actual_names)} != expected {sorted(want_names)}")

    seen_inodes = set()
    rows = []
    for u in range(want_n):
        p = copy_dir / f"u{u:02d}"
        st = os.lstat(p)
        if not stat.S_ISREG(st.st_mode):
            raise ValueError(f"{p.name}: not a regular file (symlink or special refused)")
        if (st.st_mode & 0o111) == 0:
            raise ValueError(f"{p.name}: not executable")
        ino_key = (st.st_dev, st.st_ino)
        if ino_key in seen_inodes:
            raise ValueError(f"{p.name}: duplicate inode {ino_key} (hardlink/alias refused)")
        seen_inodes.add(ino_key)
        arm = u % 4
        side = "A" if arm in (0, 3) else "B"
        exp_sha = sha_a if side == "A" else sha_b
        got_sha = sha256_file(p)
        if got_sha != exp_sha:
            raise ValueError(
                f"{p.name} (set={u//4} arm={BOTH_ARMS[arm]} side={side}): SHA-256 mismatch got={got_sha} expected={exp_sha}"
            )
        rows.append({"unit": f"u{u:02d}", "set": u // 4, "arm": BOTH_ARMS[arm], "side": side, "ino": st.st_ino, "size": st.st_size, "sha256": got_sha})
    return rows


def both_orders_step(raw_round: int, slot: int) -> tuple[int, int, int, int, int]:
    """Exact replica of bench.c:wfb_both_orders_step -> (set, order, arm, unit, rep)."""
    set_idx = slot // 16
    in_set = slot % 16
    half = in_set // 8
    parity = ((raw_round - 1) & 1) if raw_round > 0 else 0
    order = half ^ parity
    in_order = in_set % 8
    k0 = in_order // 2
    rep = in_order & 1
    arm = k0 if order == 0 else ((k0 + 2) & 3)
    unit = set_idx * 4 + arm
    return set_idx, order, arm, unit, rep


def _parse_kv_map(toks: list[str], start: int) -> dict[str, str]:
    out = {}
    for t in toks[start:]:
        if "=" not in t:
            raise ValueError(f"malformed kv token '{t}'")
        k, v = t.split("=", 1)
        if not k or not v or k in out:
            raise ValueError(f"invalid or duplicate key in token '{t}'")
        out[k] = v
    return out


def _u64(s: str, name: str, positive: bool = False) -> int:
    if not re.fullmatch(r"[0-9]+", s):
        raise ValueError(f"non-integer {name}='{s}'")
    v = int(s)
    if positive and v <= 0:
        raise ValueError(f"non-positive {name}={v}")
    return v


def _median_odd_int(vals: list[int]) -> int:
    assert len(vals) % 2 == 1 and len(vals) > 0
    s = sorted(vals)
    return s[len(s) // 2]


def _both_orders_contrast(a1: float, b1: float, b2: float, a2: float) -> float:
    return 0.5 * (math.log(b1) + math.log(b2) - math.log(a1) - math.log(a2))


def _files_ci(z: list[float]) -> dict:
    n = len(z)
    zbar = sum(z) / n
    ss = sum((x - zbar) ** 2 for x in z)
    se = math.sqrt(ss / (n * (n - 1)))
    rad = T975[n - 1] * se
    return {"ratio": math.exp(zbar), "low": math.exp(zbar - rad), "high": math.exp(zbar + rad), "df": n - 1}


def _trimmed_rounds_ci(d: list[float]) -> dict:
    """Exact replica of bench.c:wfb_trimmed_log_ci (20% two-sided trimmed Student-t, Winsorized variance)."""
    n = len(d)
    s = sorted(d)
    k = n // 5 if n >= 5 else 0
    m = n - 2 * k
    trimmed = s[k:n - k]
    mean = sum(trimmed) / m
    # Winsorized variance matching bench.c:wfb_trimmed_log_ci
    lo_val = s[k]
    hi_val = s[n - 1 - k]
    wins = [lo_val] * k + trimmed + [hi_val] * k
    wmean = sum(wins) / n
    ssw = sum((x - wmean) ** 2 for x in wins)
    # Exact bench.c:1386 Tukey-McLaughlin SE: sqrt(sq / (n - 1)) * sqrt(n) / m
    se = math.sqrt(ssw / (n - 1)) * math.sqrt(n) / m
    rad = T975[m - 1] * se
    return {"ratio": math.exp(mean), "low": math.exp(mean - rad), "high": math.exp(mean + rad), "k": k, "df": m - 1}


HALF_ULP_6 = 5e-7 + 1e-12

RE_CI_TIME_LINE = re.compile(
    r"both-orders \| time\s+\| B/A \| between-files ([0-9]+\.[0-9]{6}) \[([0-9]+\.[0-9]{6}), ([0-9]+\.[0-9]{6})\] .* \| between-rounds ([0-9]+\.[0-9]{6}) \[([0-9]+\.[0-9]{6}), ([0-9]+\.[0-9]{6})\]"
)
RE_CI_CYC_LINE = re.compile(
    r"both-orders \| cycles\s+\| B/A \| between-files ([0-9]+\.[0-9]{6}) \[([0-9]+\.[0-9]{6}), ([0-9]+\.[0-9]{6})\] .* \| between-rounds ([0-9]+\.[0-9]{6}) \[([0-9]+\.[0-9]{6}), ([0-9]+\.[0-9]{6})\]"
)


def verify_printed_ci_text(text: str, wall_ci: dict, cyc_ci: dict | None, label: str) -> tuple[str, str | None]:
    """Validate ALL SIX printed 6-decimal numbers for time AND ALL SIX for cycles within half-ULP (<= 5e-7)."""
    m_t = RE_CI_TIME_LINE.search(text)
    if not m_t:
        raise ValueError(f"{label}: missing 6-decimal time CI line:\n{text}")
    for got_s, exp_v, fld in (
        (m_t.group(1), wall_ci["files"]["ratio"], "wall.files.ratio"),
        (m_t.group(2), wall_ci["files"]["low"], "wall.files.low"),
        (m_t.group(3), wall_ci["files"]["high"], "wall.files.high"),
        (m_t.group(4), wall_ci["rounds"]["ratio"], "wall.rounds.ratio"),
        (m_t.group(5), wall_ci["rounds"]["low"], "wall.rounds.low"),
        (m_t.group(6), wall_ci["rounds"]["high"], "wall.rounds.high"),
    ):
        err = abs(float(got_s) - exp_v)
        if err > HALF_ULP_6:
            raise ValueError(f"{label} mismatch on {fld}: printed={got_s} vs exact={exp_v:.9f} (|diff|={err:.3e} > 5e-7)")

    cyc_line = None
    if cyc_ci is not None:
        m_c = RE_CI_CYC_LINE.search(text)
        if not m_c:
            raise ValueError(f"{label}: missing 6-decimal cycles CI line:\n{text}")
        for got_s, exp_v, fld in (
            (m_c.group(1), cyc_ci["files"]["ratio"], "cycles.files.ratio"),
            (m_c.group(2), cyc_ci["files"]["low"], "cycles.files.low"),
            (m_c.group(3), cyc_ci["files"]["high"], "cycles.files.high"),
            (m_c.group(4), cyc_ci["rounds"]["ratio"], "cycles.rounds.ratio"),
            (m_c.group(5), cyc_ci["rounds"]["low"], "cycles.rounds.low"),
            (m_c.group(6), cyc_ci["rounds"]["high"], "cycles.rounds.high"),
        ):
            err = abs(float(got_s) - exp_v)
            if err > HALF_ULP_6:
                raise ValueError(f"{label} mismatch on {fld}: printed={got_s} vs exact={exp_v:.9f} (|diff|={err:.3e} > 5e-7)")
        cyc_line = m_c.group(0)
    return m_t.group(0), cyc_line


def _estimate_metric(vals: dict, sets: int, rounds: int) -> dict:
    set_f, set_r = [], []
    for s in range(sets):
        mf = [_median_odd_int(vals[0][s][a]) for a in range(4)]
        mr = [_median_odd_int(vals[1][s][a]) for a in range(4)]
        set_f.append(_both_orders_contrast(mf[0], mf[1], mf[2], mf[3]))
        set_r.append(_both_orders_contrast(mr[0], mr[1], mr[2], mr[3]))
    z = [0.5 * (set_f[s] + set_r[s]) for s in range(sets)]

    d = []
    for r in range(rounds):
        rf = sum(_both_orders_contrast(vals[0][s][0][r], vals[0][s][1][r], vals[0][s][2][r], vals[0][s][3][r]) for s in range(sets)) / sets
        rr = sum(_both_orders_contrast(vals[1][s][0][r], vals[1][s][1][r], vals[1][s][2][r], vals[1][s][3][r]) for s in range(sets)) / sets
        d.append(0.5 * (rf + rr))
    return {"files": _files_ci(z), "rounds": _trimmed_rounds_ci(d)}


def parse_and_validate_both_orders_raw(
    raw_path: Path,
    want_sets: int,
    want_rounds: int = 25,
    require_cycles: bool = True,
    stock_wf_bench: Path | None = None,
) -> dict:
    """Strictly validate one --both-orders raw file and cross-check with stock wf_bench --read-raw."""
    raw_bytes = raw_path.read_bytes()
    if b"\x00" in raw_bytes:
        raise ValueError(f"{raw_path}: embedded NUL byte")
    if not raw_bytes or not raw_bytes.endswith(b"\n"):
        raise ValueError(f"{raw_path}: empty or missing trailing newline")
    lines = raw_bytes.decode("ascii").split("\n")[:-1]
    idx = 0
    if not lines:
        raise ValueError(f"{raw_path}: empty raw file")

    # 1. Header
    htoks = lines[idx].split(" ")
    idx += 1
    if len(htoks) != 9 or htoks[0] != "both-orders":
        raise ValueError(f"{raw_path}:1: invalid both-orders header")
    hm = _parse_kv_map(htoks, 1)
    sets = _u64(hm.get("sets", ""), "sets", True)
    rounds = _u64(hm.get("rounds", ""), "rounds", True)
    rep = _u64(hm.get("repeat", ""), "repeat", True)
    cc = _u64(hm.get("core_cycles", ""), "core_cycles", False)
    if (hm.get("a1"), hm.get("b1"), hm.get("b2"), hm.get("a2")) != BOTH_ARMS:
        raise ValueError(f"{raw_path}:1: non-canonical arm labels in header")
    if rep != 2 or cc not in (0, 1):
        raise ValueError(f"{raw_path}:1: invalid repeat={rep} or core_cycles={cc}")
    if sets != want_sets:
        raise ValueError(f"{raw_path}:1: header declares sets={sets}, expected {want_sets}")
    if rounds != want_rounds:
        raise ValueError(f"{raw_path}:1: header declares rounds={rounds}, expected {want_rounds}")
    if require_cycles and cc != 1:
        raise ValueError(f"{raw_path}:1: core_cycles=0 but required")
    has_cycles = cc == 1

    # 2. First block (4*sets)
    want_first_toks = 11 if has_cycles else 8
    prev_set = 0
    prev_arm = 0
    for u in range(4 * sets):
        if idx >= len(lines):
            raise ValueError(f"{raw_path}: truncated in first block at u={u}")
        toks = lines[idx].split(" ")
        lno = idx + 1
        idx += 1
        exp_set, exp_arm = u // 4, u % 4
        if len(toks) != want_first_toks or toks[0] != "first":
            raise ValueError(f"{raw_path}:{lno}: malformed first line")
        kv = _parse_kv_map(toks, 1)
        if kv.get("order") != "initial" or _u64(kv.get("set", ""), "set") != exp_set or kv.get("arm") != BOTH_ARMS[exp_arm] or kv.get("label") != BOTH_ARMS[exp_arm]:
            raise ValueError(f"{raw_path}:{lno}: misplaced first line")
        _u64(kv.get("wall_ns", ""), "wall_ns", True)
        _u64(kv.get("faults", ""), "faults")
        _u64(kv.get("rss_kb", ""), "rss_kb")
        if has_cycles:
            c = _u64(kv.get("cycles", ""), "cycles", True)
            cu = _u64(kv.get("cycles_u", ""), "cycles_u")
            ck = _u64(kv.get("cycles_k", ""), "cycles_k")
            if cu + ck != c:
                raise ValueError(f"{raw_path}:{lno}: cycles_u+cycles_k != cycles")
        prev_set, prev_arm = exp_set, exp_arm

    # 3. Warmup (round 0) + sample rounds (1..rounds)
    wall = {o: {s: {a: [] for a in range(4)} for s in range(sets)} for o in (0, 1)}
    cyc = {o: {s: {a: [] for a in range(4)} for s in range(sets)} for o in (0, 1)}
    cyc_u = {o: {s: {a: [] for a in range(4)} for s in range(sets)} for o in (0, 1)}
    cyc_k = {o: {s: {a: [] for a in range(4)} for s in range(sets)} for o in (0, 1)}
    flts = {o: {s: {a: [] for a in range(4)} for s in range(sets)} for o in (0, 1)}

    round_runs = 16 * sets
    want_samp_toks = 17 if has_cycles else 14
    for raw_r in range(rounds + 1):
        exp_kind = "warmup" if raw_r == 0 else "sample"
        for slot in range(round_runs):
            if idx >= len(lines):
                raise ValueError(f"{raw_path}: truncated at {exp_kind} round={raw_r} slot={slot}")
            toks = lines[idx].split(" ")
            lno = idx + 1
            idx += 1
            if len(toks) != want_samp_toks or toks[0] != exp_kind:
                raise ValueError(f"{raw_path}:{lno}: invalid/missing/misplaced {exp_kind} at round={raw_r} slot={slot} (got '{toks[0]}')")
            kv = _parse_kv_map(toks, 1)
            exp_set, exp_ord, exp_arm, _unit, exp_rep = both_orders_step(raw_r, slot)
            exp_och = "F" if exp_ord == 0 else "R"
            exp_state = "self" if exp_rep == 1 else "other"
            pred_self = (prev_set == exp_set and prev_arm == exp_arm)
            if (
                _u64(kv.get("round", ""), "round") != raw_r
                or kv.get("order") != exp_och
                or _u64(kv.get("set", ""), "set") != exp_set
                or _u64(kv.get("slot", ""), "slot") != slot
                or kv.get("arm") != BOTH_ARMS[exp_arm]
                or kv.get("label") != BOTH_ARMS[exp_arm]
                or _u64(kv.get("prev_set", ""), "prev_set") != prev_set
                or kv.get("prev_arm") != BOTH_ARMS[prev_arm]
                or kv.get("prev") != BOTH_ARMS[prev_arm]
                or kv.get("state") != exp_state
                or pred_self != (exp_rep == 1)
            ):
                raise ValueError(f"{raw_path}:{lno}: schedule/predecessor/state mismatch at round={raw_r} slot={slot}")
            w = _u64(kv.get("wall_ns", ""), "wall_ns", True)
            fl = _u64(kv.get("faults", ""), "faults")
            _u64(kv.get("rss_kb", ""), "rss_kb")
            c = cu = ck = 0
            if has_cycles:
                c = _u64(kv.get("cycles", ""), "cycles", True)
                cu = _u64(kv.get("cycles_u", ""), "cycles_u")
                ck = _u64(kv.get("cycles_k", ""), "cycles_k")
                if cu + ck != c:
                    raise ValueError(f"{raw_path}:{lno}: cycles_u+cycles_k != cycles")
            if raw_r > 0 and exp_rep == 1:
                wall[exp_ord][exp_set][exp_arm].append(w)
                flts[exp_ord][exp_set][exp_arm].append(fl)
                if has_cycles:
                    cyc[exp_ord][exp_set][exp_arm].append(c)
                    cyc_u[exp_ord][exp_set][exp_arm].append(cu)
                    cyc_k[exp_ord][exp_set][exp_arm].append(ck)
            prev_set, prev_arm = exp_set, exp_arm

    # 4. Closing footer at exact EOF
    if idx != len(lines) - 1:
        raise ValueError(f"{raw_path}: expected footer at line {idx+1}, total lines={len(lines)}")
    ftoks = lines[idx].split(" ")
    if len(ftoks) != 5 or ftoks[0] != "both-orders-end":
        raise ValueError(f"{raw_path}:{idx+1}: missing or invalid both-orders-end footer")
    fm = _parse_kv_map(ftoks, 1)
    if (
        _u64(fm.get("sets", ""), "sets") != sets
        or _u64(fm.get("rounds", ""), "rounds") != rounds
        or _u64(fm.get("warmup", ""), "warmup") != 16 * sets
        or _u64(fm.get("samples", ""), "samples") != rounds * 16 * sets
    ):
        raise ValueError(f"{raw_path}:{idx+1}: mismatched both-orders-end counts")

    # 5. Exact integer boundary arithmetic on 4N per-side odd-R after-self medians!
    meds_wall_a, meds_wall_b = [], []
    meds_cyc_a, meds_cyc_b = [], []
    meds_cu_a, meds_cu_b = [], []
    meds_ck_a, meds_ck_b = [], []
    meds_flt_a, meds_flt_b = [], []
    for o in (0, 1):
        for s in range(sets):
            for a in (0, 3):  # A1, A2
                meds_wall_a.append(_median_odd_int(wall[o][s][a]))
                meds_flt_a.append(_median_odd_int(flts[o][s][a]))
                if has_cycles:
                    meds_cyc_a.append(_median_odd_int(cyc[o][s][a]))
                    meds_cu_a.append(_median_odd_int(cyc_u[o][s][a]))
                    meds_ck_a.append(_median_odd_int(cyc_k[o][s][a]))
            for a in (1, 2):  # B1, B2
                meds_wall_b.append(_median_odd_int(wall[o][s][a]))
                meds_flt_b.append(_median_odd_int(flts[o][s][a]))
                if has_cycles:
                    meds_cyc_b.append(_median_odd_int(cyc[o][s][a]))
                    meds_cu_b.append(_median_odd_int(cyc_u[o][s][a]))
                    meds_ck_b.append(_median_odd_int(cyc_k[o][s][a]))

    k_factors = 4 * sets
    pa = 1
    pb = 1
    for x in meds_wall_a:
        pa *= x
    for x in meds_wall_b:
        pb *= x
    lhs_100 = pb * (100 ** k_factors)
    rhs_101 = pa * (101 ** k_factors)
    exact_over_1pct = lhs_100 > rhs_101
    exact_eq_1pct = lhs_100 == rhs_101
    geom_wall_ratio = (pb / pa) ** (1.0 / k_factors)

    wall_ci = _estimate_metric(wall, sets, rounds)
    cyc_ci = _estimate_metric(cyc, sets, rounds) if has_cycles else None

    # 6. Cross-check ALL 12 numbers (6 time + 6 cycles) with stock unmodified wf_bench --read-raw at half-ULP (<= 5e-7)
    stock_out = ""
    if stock_wf_bench is not None:
        cmd = [str(stock_wf_bench), "--pair", "--both-orders", "--copies", str(sets), "--reps", str(rounds)]
        if require_cycles:
            cmd.append("--core-cycles")
        cmd.extend(["--read-raw", str(raw_path)])
        cp = subprocess.run(cmd, capture_output=True, text=True)
        if cp.returncode != 0:
            raise ValueError(f"stock wf_bench --read-raw REJECTED {raw_path} (rc={cp.returncode}): {cp.stderr.strip()}")
        stock_out = cp.stdout
        verify_printed_ci_text(stock_out, wall_ci, cyc_ci if has_cycles else None, f"stock --read-raw({raw_path.name})")

    return {
        "sets": sets,
        "rounds": rounds,
        "has_cycles": has_cycles,
        "k_factors": k_factors,
        "first_count": 4 * sets,
        "warmup_count": 16 * sets,
        "sample_count": rounds * 16 * sets,
        "after_self_count": rounds * 8 * sets,
        "pa": pa,
        "pb": pb,
        "exact_over_1pct": exact_over_1pct,
        "exact_eq_1pct": exact_eq_1pct,
        "geom_wall_ratio": geom_wall_ratio,
        "wall_ci": wall_ci,
        "cycles_ci": cyc_ci,
        "mean_med_wall_ns_a": sum(meds_wall_a) / k_factors,
        "mean_med_wall_ns_b": sum(meds_wall_b) / k_factors,
        "mean_med_cyc_a": (sum(meds_cyc_a) / k_factors) if has_cycles else 0.0,
        "mean_med_cyc_b": (sum(meds_cyc_b) / k_factors) if has_cycles else 0.0,
        "mean_med_cu_a": (sum(meds_cu_a) / k_factors) if has_cycles else 0.0,
        "mean_med_cu_b": (sum(meds_cu_b) / k_factors) if has_cycles else 0.0,
        "mean_med_ck_a": (sum(meds_ck_a) / k_factors) if has_cycles else 0.0,
        "mean_med_ck_b": (sum(meds_ck_b) / k_factors) if has_cycles else 0.0,
        "mean_med_faults_a": sum(meds_flt_a) / k_factors,
        "mean_med_faults_b": sum(meds_flt_b) / k_factors,
        "faults_delta": (sum(meds_flt_b) - sum(meds_flt_a)) / k_factors,
        "stock_read_raw": stock_out.strip(),
    }
