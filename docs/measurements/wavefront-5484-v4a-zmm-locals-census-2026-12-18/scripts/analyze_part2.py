#!/usr/bin/env python3
"""Part 2 exact DWARF inline+line attribution of cycles, L1D misses, and L2DC misses."""
import json
import os
import re
import subprocess
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(os.environ.get("ROOT", os.path.expanduser("~/buster-fast-bench/census-5484-v4a-zmm-locals")))
BIN = ROOT / "bin/buster-wf-cc-gline"
P2 = ROOT / "results/part2_perf"
CORPORA = ["sqlite3", "shell", "lua", "musl", "radbin", "lnk", "raddbg"]


def parse_perf_stat_json(path: Path) -> dict:
    out = {}
    for line in path.read_text().splitlines():
        line = line.strip()
        if not line or not line.startswith("{"):
            continue
        obj = json.loads(line)
        ev = obj.get("event")
        if not ev:
            continue
        val_s = obj.get("counter-value", "0")
        if val_s in ("<not supported>", "<not counted>"):
            continue
        val = float(val_s)
        run_pct = float(obj.get("pcnt-running", 100.0))
        ev_time = float(obj.get("event-runtime", 0.0))
        out[ev] = {"val": val, "pcnt": run_pct, "runtime": ev_time}
    return out


def symbolize_ips(ips: list[str]) -> dict[str, list[tuple[str, str, int]]]:
    """Return ip -> list of (func, basename, line) from innermost to outermost via llvm-symbolizer / addr2line."""
    if not ips:
        return {}
    # Prefer llvm-symbolizer next to benchpress clang, fallback to addr2line
    clang = os.environ.get("CLANG", "")
    sym_bin = None
    if clang:
        cand = Path(clang).parent / "llvm-symbolizer"
        if cand.exists():
            sym_bin = str(cand)
    if sym_bin is None:
        for cand in ("llvm-symbolizer", "addr2line"):
            r = subprocess.run(["which", cand], capture_output=True, text=True)
            if r.returncode == 0:
                sym_bin = r.stdout.strip()
                break
    res: dict[str, list[tuple[str, str, int]]] = {}
    if sym_bin and "llvm-symbolizer" in sym_bin:
        inp = "\n".join(ips) + "\n"
        p = subprocess.run(
            [sym_bin, "--inlines", "--output-style=JSON", "-e", str(BIN)],
            input=inp, capture_output=True, text=True, check=True,
        )
        lines = [l for l in p.stdout.splitlines() if l.strip()]
        if len(lines) != len(ips):
            raise RuntimeError(f"llvm-symbolizer JSON line mismatch: got {len(lines)} for {len(ips)} IPs")
        for ip, line in zip(ips, lines):
            obj = json.loads(line)
            frames = []
            for sym_obj in obj.get("Symbol", []):
                fn = sym_obj.get("FunctionName", "??") or "??"
                fp = sym_obj.get("FileName", "") or ""
                ln = int(sym_obj.get("Line", 0) or 0)
                frames.append((fn, os.path.basename(fp) if fp else "", ln))
            res[ip] = frames
    else:
        inp = "\n".join(ips) + "\n"
        p = subprocess.run(
            ["addr2line", "-a", "-i", "-f", "-e", str(BIN)],
            input=inp, capture_output=True, text=True, check=True,
        )
        cur_ip = None
        lines = p.stdout.splitlines()
        idx = 0
        ip_idx = 0
        while idx < len(lines):
            if lines[idx].startswith("0x") and ip_idx < len(ips):
                cur_ip = ips[ip_idx]
                ip_idx += 1
                res[cur_ip] = []
                idx += 1
                continue
            if cur_ip is not None and idx + 1 < len(lines):
                fn = lines[idx].strip()
                loc = lines[idx + 1].strip().split()[0]
                if ":" in loc:
                    fp, ln_s = loc.rsplit(":", 1)
                    try:
                        ln = int(ln_s)
                    except ValueError:
                        ln = 0
                    res[cur_ip].append((fn, os.path.basename(fp), ln))
                idx += 2
            else:
                idx += 1
    return res


# Exact line sets in clean origin/main @ 7f176179
BINDS_READ_STRICT_LOWER = {
    772, 1527, 2915, 3060, 3209, 3432, 3862, 4458, 4603,
    6561, 7003, 7299, 7411, 7415, 7447, 8715, 8741, 8921,
    9852, 9892, 11057, 11092, 11102, 11115, 11632, 12330, 12368, 12431,
    13785, 16193, 17039, 17576, 17764, 17765, 17767, 18174, 18190, 18356, 18358,
}
BINDS_READ_SKID_LOWER = BINDS_READ_STRICT_LOWER | {
    # Immediately dependent wf_bind_is_fast / wf_bind_sym_kind / load-use skid lines
    7412, 7419, 7448, 7449, 7450,
    9853, 9855, 9891,
    18175, 18182, 18183, 18187, 18191, 18195, 18357,
    6562, 7004, 7300, 8742,
}
BINDS_READ_STRICT_C17 = {2923, 4696, 4716, 4821}
BINDS_READ_SKID_C17 = BINDS_READ_STRICT_C17 | {4697, 4717, 4822}

MACRO_BITS_INTERN = {350, 351, 352, 375, 376, 377, 2247, 2379, 2388, 2746, 2748, 3176, 3177, 3178, 3179, 3180, 4300}
MACRO_BITS_PP = {
    394, 603, 691, 700, 1445, 2029, 2030, 2115, 3643, 3661, 3684,
    3785, 3807, 3865, 4374, 4443, 4844, 5185, 7073, 7462, 7528, 7572,
    11319, 11342, 12654, 13345, 13611, 14171, 14710, 14782, 19950, 20693, 21006,
}

UNDO_LINES_LOWER = (
    set(range(10377, 10420))  # wf_bind_push + wf_bind_pop_to
    | set(range(18518, 18531))  # slow params undo push
    | {18543, 18552, 18567, 18577, 18627, 18641, 18673, 18680, 18690, 18697}
    | set(range(18805, 18834))  # fast params undo + binds write
    | set(range(8297, 8302))   # stmt-expr undo pop
    | set(range(2585, 2597)) | set(range(2617, 2625))  # lazy struct unwind/re-apply
    | set(range(20947, 20959)) | set(range(20992, 21000))  # lazy proto unwind/re-apply
)

T1S_FNS = ("wf_intern_batch_t1s_4w", "wf_intern_batch_t1s_4w_mac", "wf_intern_t1s_miss_ctx")
T1M_FNS = ("wf_intern_batch_t1_2w", "wf_intern_batch_t1_2w_mac", "wf_intern_resolve_t1_mask_cold")
T1L_FNS = ("wf_intern_batch_t1l", "wf_intern_l2", "wf_intern_drain_t1l_mac_cold")
SCAN_FNS = ("wf_intern_block_scan", "wf_intern_tile", "wf_intern_tile_batch_mac_cold")


def classify_ip(sym: str, frames: list[tuple[str, str, int]]) -> tuple[str, str]:
    """Return (strict_bucket, skid_bucket), checking both outer symbol AND full DWARF inline chain."""
    frame_fns = [fn for fn, _, _ in frames]

    # 1. Check innermost-out for explicit macro-bits probes inside intern
    for fn, base, ln in frames:
        if base == "c_wavefront_intern.c" and ln in MACRO_BITS_INTERN:
            return ("is_macro_bits_intern", "is_macro_bits_intern")

    # 2. Check T1S / T1M / T1L in both outer sym AND inlined frames (innermost match wins!)
    for target in T1S_FNS:
        if sym == target or target in frame_fns:
            return (target, target)
    for target in T1M_FNS:
        if sym == target or target in frame_fns:
            return (target, target)
    for target in T1L_FNS:
        if sym == target or target in frame_fns:
            return ("t1l_l2", "t1l_l2")

    # 3. Check inline chain for wf_bind_push / wf_bind_pop_to / wf_pp_id_is_macro_bit / wf_batch_tag_macro_kind
    for fn, base, ln in frames:
        if fn in ("wf_bind_push", "wf_bind_pop_to"):
            return ("wf_undo", "wf_undo")
        if fn in ("wf_pp_id_is_macro_bit", "wf_batch_tag_macro_kind"):
            return ("is_macro_bits_pp", "is_macro_bits_pp")

    # 4. Line-based checks across inline chain (handles wf_bind_is_fast/wf_bind_sym_kind inlined from c_wavefront_base.h!)
    bind_helper_fns = ("wf_bind_is_fast", "wf_bind_is_local_reg", "wf_bind_is_local_stack", "wf_bind_sym_kind")
    has_bind_helper = any(fn in bind_helper_fns for fn, _, _ in frames)
    for fn, base, ln in frames:
        if base == "c_wavefront_lower.c":
            if ln in UNDO_LINES_LOWER:
                return ("wf_undo", "wf_undo")
            if ln in BINDS_READ_STRICT_LOWER:
                return ("binds_read_fb", "binds_read_fb")
            if ln in BINDS_READ_SKID_LOWER or has_bind_helper:
                return ("other", "binds_read_fb")
            break
        elif base == "c_wavefront_c17_cold.c":
            if ln in BINDS_READ_STRICT_C17:
                return ("binds_read_fb", "binds_read_fb")
            if ln in BINDS_READ_SKID_C17 or has_bind_helper:
                return ("other", "binds_read_fb")
            break
        elif base == "c_wavefront_pp.c":
            if ln in MACRO_BITS_PP:
                return ("is_macro_bits_pp", "is_macro_bits_pp")
            break
        elif base == "c_wavefront_intern.c":
            if ln in MACRO_BITS_INTERN:
                return ("is_macro_bits_intern", "is_macro_bits_intern")
            break

    # 5. Remaining intern scan/tile overhead
    for target in SCAN_FNS:
        if sym == target or target in frame_fns:
            return ("intern_scan_other", "intern_scan_other")

    return ("other", "other")


def main() -> None:
    # Collect all unique IPs across all corpora & events to symbolize in ONE fast call
    all_ips = set()
    hist_cache = {}
    for c in CORPORA:
        for ev in ("cycles", "l1d", "l2dc"):
            p = P2 / c / f"ip_hist_{ev}.tsv"
            if not p.exists():
                continue
            rows = []
            for line in p.read_text().splitlines():
                parts = line.split("\t")
                if len(parts) < 3:
                    continue
                cnt = int(parts[0])
                ip = parts[1].strip()
                if not ip.startswith("0x"):
                    ip = "0x" + ip
                sym = parts[2].strip().split("+")[0]
                rows.append((cnt, ip, sym))
                all_ips.add(ip)
            hist_cache[(c, ev)] = rows

    ip_list = sorted(all_ips)
    print(f"Symbolizing {len(ip_list)} unique IPs from {BIN}...", file=sys.stderr)
    ip_map = symbolize_ips(ip_list)

    out_rows = []
    out_rows.append("\t".join([
        "corpus", "event", "stat_total", "running_pct", "throttle", "samples_bin", "est_total_from_samples",
        "t1s_4w", "t1s_4w_mac", "t1s_miss", "t1m_2w", "t1m_2w_mac", "t1m_miss", "t1l_l2", "intern_scan",
        "is_macro_bits_intern", "is_macro_bits_pp",
        "binds_read_fb_strict", "binds_read_fb_skid", "wf_undo",
        "total_4step_strict", "total_4step_skid",
    ]))

    ev_key_map = {
        "cycles": ("stat1.json", "cycles:u"),
        "l1d": ("stat2.json", "L1-dcache-load-misses:u"),
        "l2dc": ("stat2.json", "cpu/event=0x64,umask=0x08/u"),
    }

    for c in CORPORA:
        if not (P2 / c / "stat1.json").exists():
            continue
        s1 = parse_perf_stat_json(P2 / c / "stat1.json")
        s2 = parse_perf_stat_json(P2 / c / "stat2.json")
        stats = {**s1, **s2}
        for ev in ("cycles", "l1d", "l2dc"):
            _, ev_name = ev_key_map[ev]
            st_info = stats[ev_name]
            stat_total = st_info["val"]
            run_pct = st_info["pcnt"]

            thr_txt = (P2 / c / f"rec_{ev}.throttle").read_text().strip()
            m_t = re.search(r"throttle_events=(\d+)\s+period=(\d+)\s+reps=(\d+)", thr_txt)
            thr = int(m_t.group(1))
            per = int(m_t.group(2))
            reps = int(m_t.group(3))

            rows = hist_cache.get((c, ev), [])
            tot_samp = sum(r[0] for r in rows)
            est_total = (tot_samp * per) / float(reps) if reps > 0 else 0.0
            scale = stat_total / float(tot_samp) if tot_samp > 0 else 0.0

            b_strict = defaultdict(float)
            b_skid = defaultdict(float)
            for cnt, ip, sym in rows:
                sb, kb = classify_ip(sym, ip_map.get(ip, []))
                b_strict[sb] += cnt * scale
                b_skid[kb] += cnt * scale

            t1s_4w = b_strict["wf_intern_batch_t1s_4w"]
            t1s_mac = b_strict["wf_intern_batch_t1s_4w_mac"]
            t1s_miss = b_strict["wf_intern_t1s_miss_ctx"]
            t1m_2w = b_strict["wf_intern_batch_t1_2w"]
            t1m_mac = b_strict["wf_intern_batch_t1_2w_mac"]
            t1m_miss = b_strict["wf_intern_resolve_t1_mask_cold"]
            t1l_l2 = b_strict["t1l_l2"]
            iscan = b_strict["intern_scan_other"]
            mb_int = b_strict["is_macro_bits_intern"]
            mb_pp = b_strict["is_macro_bits_pp"]
            br_st = b_strict["binds_read_fb"]
            br_sk = b_skid["binds_read_fb"]
            undo = b_strict["wf_undo"]

            tot4_strict = t1s_4w + t1s_mac + t1s_miss + t1m_2w + t1m_mac + t1m_miss + mb_int + mb_pp + br_st + undo
            tot4_skid = t1s_4w + t1s_mac + t1s_miss + t1m_2w + t1m_mac + t1m_miss + mb_int + mb_pp + br_sk + undo

            out_rows.append("\t".join([
                c, ev, f"{stat_total:.0f}", f"{run_pct:.2f}", str(thr), str(tot_samp), f"{est_total:.0f}",
                f"{t1s_4w:.0f}", f"{t1s_mac:.0f}", f"{t1s_miss:.0f}",
                f"{t1m_2w:.0f}", f"{t1m_mac:.0f}", f"{t1m_miss:.0f}",
                f"{t1l_l2:.0f}", f"{iscan:.0f}",
                f"{mb_int:.0f}", f"{mb_pp:.0f}",
                f"{br_st:.0f}", f"{br_sk:.0f}", f"{undo:.0f}",
                f"{tot4_strict:.0f}", f"{tot4_skid:.0f}",
            ]))

    out_path = ROOT / "results/part2_attribution.tsv"
    out_path.write_text("\n".join(out_rows) + "\n")
    print("\n".join(out_rows))


if __name__ == "__main__":
    main()
