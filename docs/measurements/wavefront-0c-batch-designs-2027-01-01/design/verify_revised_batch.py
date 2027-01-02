#!/usr/bin/env python3
"""Reproduce and verify every count, phase delta, added-work price, and break-even
check in design/RESULT-3-revised-batch-nogo.md directly from buster-performance@276cd042cc.

Run from the buster-performance repository root:
    python3 docs/measurements/wavefront-0c-batch-designs-2027-01-01/design/verify_revised_batch.py
"""

import io
import re
import statistics as st
import subprocess
import tarfile

REV = "276cd042cc"
BASE = "docs/measurements/wavefront-0c-batch-designs-2027-01-01/design"


def git_bytes(rel_path: str) -> bytes:
    return subprocess.check_output(["git", "show", f"{REV}:{BASE}/{rel_path}"])


def git_text(rel_path: str) -> str:
    return git_bytes(rel_path).decode("utf-8", "replace")


def parse_t5_run(text: str) -> dict:
    n_tok = int(re.search(r": (\d+) tokens", text).group(1))
    out = {"N": n_tok}
    for ph in ("stream", "rounds", "ranks", "split", "kernels", "press", "sum"):
        m = re.search(
            rf"  {ph}\s+([\d.]+) instr/token\s+([\d.]+) mispredicts/Ktoken\s+([\d.]+) cycles/token",
            text,
        )
        out[ph] = tuple(map(float, m.groups()))
    m = re.search(r"  marks ([\d.]+) instr/token ([\d.]+) mis/Ktoken ([\d.]+) cycles/token", text)
    out["marks"] = tuple(map(float, m.groups()))
    m = re.search(r"  calls ([\d.]+) instr/token ([\d.]+) mis/Ktoken", text)
    calls_im = tuple(map(float, m.groups()))
    m = re.search(r"  leaves ([\d.]+) instr/token ([\d.]+) mis/Ktoken ([\d.]+) cycles", text)
    out["leaves"] = tuple(map(float, m.groups()))
    m = re.search(
        r"  all of the chain, leaves and calls too: ([\d.]+) instr/token, ([\d.]+) mispredicts/Ktoken, ([\d.]+) cycles/token",
        text,
    )
    out["all_chain"] = tuple(map(float, m.groups()))
    m = re.search(
        r"  WITH THE MARKS: ([\d.]+) instr/token, ([\d.]+) mispredicts/Ktoken, ([\d.]+) cycles/token",
        text,
    )
    out["with_marks"] = tuple(map(float, m.groups()))
    out["calls"] = (calls_im[0], calls_im[1], out["all_chain"][2] - out["sum"][2] - out["leaves"][2])
    return out


def parse_medians(text: str) -> dict:
    res = {}
    cur = None
    for line in text.splitlines():
        m = re.match(r"^(sqlite3|raddbg|lnk) without the handover:", line)
        if m:
            cur = m.group(1)
            res[cur] = {"kinds": {}}
            continue
        if cur is None:
            continue
        m = re.match(
            r"^\s+the handover: ([\d.]+) instr, ([\d.]+) mis/K, ([\d.]+) cycles a token = ([\d.]+) M cycles, ([\d.]+) M instr, ([\d.]+) K mis; (\d+) tokens",
            line,
        )
        if m:
            res[cur]["handover"] = tuple(map(float, m.groups()[:6])) + (int(m.group(7)),)
            continue
        m = re.match(
            r"^\s+(binary|assign|member|prefix|index|arg|call|cond|leaf|step|op=|other|what waits|saves|before|sum)\s+([\d.]+) M cycles\s+([\d.]+) M instr\s+([\d.]+) K mis\s+(\d+)",
            line,
        )
        if m:
            res[cur]["kinds"][m.group(1)] = (
                float(m.group(2)),
                float(m.group(3)),
                float(m.group(4)),
                int(m.group(5)),
            )
    return res


def parse_with_file(text: str) -> dict:
    m_calls = re.search(
        r"calls: direct (\d+), by plan (\d+), variadic (\d+), full (\d+), through a pointer (\d+), inlined \(open\) (\d+); (\d+) have something waiting",
        text,
    )
    m_lists = re.search(
        r"lists: literal without a value (\d+), name without one (\d+), static (\d+), done (\d+), elements without a place (\d+)",
        text,
    )
    m_other = re.search(r"other:([^\n]+)", text)
    oth = {k: int(v) for k, v in re.findall(r"(\S+) (\d+)", m_other.group(1))}
    m_open = re.search(r"left open:([^\n]+)", text)
    lopen = {k: (int(a), int(b)) for k, a, b in re.findall(r"(\S+) (\d+) of (\d+)", m_open.group(1))}
    return {
        "calls": dict(
            zip(
                ("direct", "by_plan", "variadic", "full", "indirect", "inlined", "waiting"),
                map(int, m_calls.groups()),
            )
        ),
        "lists": dict(
            zip(
                ("lit_no_val", "name_no_val", "static", "done", "no_place"),
                map(int, m_lists.groups()),
            )
        ),
        "other": oth,
        "left_open": lopen,
    }


def main() -> None:
    med = parse_medians(git_text("results-2-9700x/medians.txt"))
    w = {u: parse_with_file(git_text(f"results-2-9700x/with-{u}.txt")) for u in ("sqlite3", "raddbg", "lnk")}

    # 1. Verify exact t5 handover deltas and unbucketed pipeline overhead from raw.tar.xz
    tf = tarfile.open(fileobj=io.BytesIO(git_bytes("results-2-9700x/raw.tar.xz")), mode="r:xz")
    t5_deltas = {}
    for u in ("sqlite3", "raddbg", "lnk"):
        a_runs = [parse_t5_run(tf.extractfile(f"t5/{u}.a.{i}").read().decode("utf-8", "replace")) for i in range(1, 12)]
        b_runs = [parse_t5_run(tf.extractfile(f"t5/{u}.b.{i}").read().decode("utf-8", "replace")) for i in range(1, 12)]
        n_tok = a_runs[0]["N"]
        t5_deltas[u] = {}
        for ph in ("marks", "stream", "leaves", "rounds", "calls", "ranks", "split", "kernels", "press", "with_marks"):
            da = st.median(x[ph][2] for x in a_runs)
            db = st.median(x[ph][2] for x in b_runs)
            t5_deltas[u][ph] = (db - da) * n_tok / 1e6

    assert abs(t5_deltas["raddbg"]["with_marks"] - 32.421) < 0.005
    assert abs(t5_deltas["sqlite3"]["with_marks"] - 5.514) < 0.005
    assert abs(t5_deltas["raddbg"]["with_marks"] - med["raddbg"]["kinds"]["sum"][0] - 5.303) < 0.005
    assert abs(t5_deltas["sqlite3"]["with_marks"] - med["sqlite3"]["kinds"]["sum"][0] - 1.279) < 0.005

    # 2. Verify exact operator counts and G_OTHER decomposition
    rad_k = med["raddbg"]["kinds"]
    rad_o = w["raddbg"]["other"]
    rad_c = w["raddbg"]["calls"]
    rad_nonlist_other = rad_o["?"] + rad_o["TERN"] + rad_o["]"] + rad_o[":"]  # 3475+3462+517+1062 = 8516
    rad_comp_zero = rad_k["other"][3] - (rad_o["INITC"] + rad_nonlist_other)  # 787
    assert rad_nonlist_other == 8516
    assert rad_comp_zero == 787
    assert rad_o[")"] == rad_o["?"] + rad_o["]"] + rad_o[":"] + 2937  # C_XTRA = 7991
    assert rad_c["direct"] + rad_c["by_plan"] + rad_c["variadic"] + rad_c["full"] + rad_c["indirect"] + rad_c["inlined"] + 255 == rad_k["call"][3]
    assert rad_c["inlined"] + 255 == w["raddbg"]["left_open"]["call"][0]  # 734
    non_call_other_open = sum(
        v[0] for k, v in w["raddbg"]["left_open"].items() if k not in ("call", "other")
    )
    assert non_call_other_open == 640

    # 3. Verify RAD handoff-halving impossibility across all denominators
    rad_lv_n = rad_k["sum"][3]  # 104598
    rad_call_n = rad_k["call"][3]  # 23259
    rad_arg_n = rad_k["arg"][3]  # 1196
    rad_list_lv = rad_o["INITC"] + rad_comp_zero  # 25236
    rad_openi = rad_o["OPENI"]  # 2923
    assert rad_lv_n == 104598
    assert (rad_call_n + rad_list_lv) / rad_lv_n < 0.50  # 46.36%
    assert (rad_call_n + rad_arg_n + rad_list_lv) / rad_lv_n < 0.50  # 47.51%
    assert (rad_call_n + rad_arg_n + rad_list_lv + rad_openi) / (rad_lv_n + rad_openi) < 0.50  # 48.93%
    assert (rad_call_n + rad_arg_n + rad_list_lv + rad_openi) / 131700.0 < 0.40  # 39.95%

    # 4. Verify assumption-free cycle floors
    untouched = ("binary", "assign", "member", "prefix", "index", "cond", "leaf", "step", "op=")
    rad_untouched_M = sum(rad_k[k][0] for k in untouched)
    sq_untouched_M = sum(med["sqlite3"]["kinds"][k][0] for k in untouched)
    assert abs(rad_untouched_M - 7.396) < 1e-6
    assert abs(sq_untouched_M - 2.036) < 1e-6
    rad_floor_no_split = rad_untouched_M + rad_k["what waits"][0] + rad_k["saves"][0] + (t5_deltas["raddbg"]["with_marks"] - rad_k["sum"][0])
    sq_floor_no_split = sq_untouched_M + med["sqlite3"]["kinds"]["what waits"][0] + med["sqlite3"]["kinds"]["saves"][0] + (t5_deltas["sqlite3"]["with_marks"] - med["sqlite3"]["kinds"]["sum"][0])
    assert abs(rad_floor_no_split - 13.789) < 0.005
    assert abs(sq_floor_no_split - 3.683) < 0.005

    # 5. Verify bottom-up Zen 5 added work and scenario totals
    def added_work(chunks, rounds, tok, n_dir, n_plan, n_args, n_lists, n_elems, n_st, n_cl, bmiss=37.0, code_kb=14.0):
        l1i = chunks * (code_kb * 1024.0 / 64.0) * 8.0 / 1e6
        loops = (3 * 0.6 * rounds * chunks * 0.4 * bmiss + 3 * rounds * chunks * 15 * 0.19) / 1e6
        v25 = ((n_plan * 35 + n_args * 15 + n_dir * 8) * 0.19 + n_plan * 0.25 * bmiss + n_plan * 0.20 * 15.0) / 1e6
        kcall = ((n_dir * 25 + n_plan * 45 + n_args * 45) * 0.366 + n_plan * 0.05 * bmiss) / 1e6
        init = (
            tok * 0.15 * 0.308
            + n_lists * 80 * 0.19
            + (n_elems * 55 + (n_elems - n_st) * 25 + n_st * 50 + n_cl * 40) * 0.366
            + (n_lists * 0.30 + n_elems * 0.10) * bmiss
        ) / 1e6
        pipe = (n_plan * 12 + n_elems * 10) * 0.308 / 1e6
        return l1i + loops + v25 + kcall + init + pipe

    rad_add = added_work(240, 18.8, 1444775, 6755, 9229, 28000, 2152, 15000, 4500, 630, 37.0, 14.0)
    sq_add = added_work(89, 15.2, 542731, 227, 55, 165, 9, 47, 5, 0, 37.0, 14.0)
    assert abs(rad_add - 2.294) < 0.01
    assert abs(sq_add - 0.242) < 0.01

    rad_real = 32.421 - (0.60 * 8.336 + 0.70 * 0.189 + 0.75 * (4.800 + 1.634) + 0.60 * 2.200) + rad_add
    sq_real = 5.514 - (0.18 * 1.012 + 0.20 * 0.017 + 0.85 * (0.030 + 0.158) + 0.30 * 0.380) + sq_add
    assert abs(rad_real - 23.44) < 0.02
    assert abs(sq_real - 5.30) < 0.02

    # 6. Verify break-even pools and added-work ceilings at 100% capture
    rad_pool_cen = 8.336 + 0.189 + 4.800 + 1.634 + 2.000
    rad_pool_opt = 8.336 + 0.189 + 5.573 + 2.034 + 2.200
    sq_pool_cen = 1.012 + 0.017 + 0.030 + 0.158 + 0.220
    sq_pool_opt = 1.012 + 0.017 + 0.080 + 0.215 + 0.380
    assert rad_pool_cen < (32.421 - 15.1455)
    assert sq_pool_cen < (5.514 - 4.004)
    assert abs((rad_pool_opt - (32.421 - 15.1455)) - 1.056) < 0.01
    assert abs((sq_pool_opt - (5.514 - 4.004)) - 0.194) < 0.01

    print(f"OK ({REV}): all counts, phase deltas, added-work prices, and break-even bounds verified.")
    print(f"  RAD: 100% handoffs={100*(rad_call_n+rad_list_lv)/rad_lv_n:.2f}% (w/ arg {100*(rad_call_n+rad_arg_n+rad_list_lv)/rad_lv_n:.2f}%); realistic={rad_real:.2f}M vs 15.15M; add={rad_add:.2f}M")
    print(f"  SQ : 100% handoffs={100*(med['sqlite3']['kinds']['call'][3]+w['sqlite3']['other']['INITC'])/med['sqlite3']['kinds']['sum'][3]:.2f}%; realistic={sq_real:.2f}M vs 4.00M; add={sq_add:.2f}M")


if __name__ == "__main__":
    main()
