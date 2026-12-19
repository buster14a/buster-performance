#!/usr/bin/env python3
import json, os

raw = os.path.expanduser("~/buster-fast-bench/5505-agy/raw/part1")

print("=== 1. STANDALONE 9700X KERNEL BENCH (4-PMC, 100% RUNNING CHECK) ===")
for c in ["sqlite3", "raddbg"]:
    for m in ["64f", "64b", "16f", "16b"]:
        txt = open(f"{raw}/kbench_{c}_{m}.txt").read().strip()
        evs = {}
        min_run = 100.0
        for line in open(f"{raw}/kbench_{c}_{m}.json"):
            line = line.strip()
            if not line: continue
            o = json.loads(line)
            if "event" in o and "counter-value" in o:
                evs[o["event"]] = float(o["counter-value"])
                if "pcnt-running" in o:
                    min_run = min(min_run, float(o["pcnt-running"]))
        reps = 200 if c == "sqlite3" else 60
        tot_reps = reps + 10
        cyc_pass = evs.get("cycles:u", 0) / tot_reps
        ins_pass = evs.get("instructions:u", 0) / tot_reps
        bm_pass = evs.get("branch-misses:u", 0) / tot_reps
        ipc = ins_pass / cyc_pass if cyc_pass else 0
        print(f"{c:7s} {m}: {txt} | perf cyc/pass={cyc_pass/1e6:.3f}M ins/pass={ins_pass/1e6:.3f}M ipc={ipc:.2f} bmiss/pass={bm_pass:.1f} min_run={min_run:.1f}%")

print("\n=== 2. PROSPECTIVE 64-TOK WINDOW & TIER CENSUS (ALL 7 CORPORA) ===")
corpora = ["sqlite3", "raddbg", "lnk", "radbin", "shell", "lua33", "musl1336"]
data = {}
for c in corpora:
    d = {}
    for line in open(f"{raw}/census_{c}.tsv"):
        k, v = line.strip().split("\t")
        d[k] = int(v)
    data[c] = d

print("\n--- A. Geometry & Window Refresh Policies ---")
print(f"{'corpus':8s} {'funcs':>6s} {'bodyTok':>9s} {'evalCls':>8s} {'topCls':>8s} {'nestCls':>7s} {'evalTok':>8s} {'tok/ev':>6s} | {'w_eval':>7s} {'w_aln64':>7s} {'w_sld16':>7s} {'ratio':>6s}")
for c in corpora:
    d = data[c]
    ec = max(1, d["eval_calls"])
    print(f"{c:8s} {d['funcs']:6d} {d['body_toks']:9d} {d['eval_calls']:8d} {d['eval_top_calls']:8d} {d['eval_nested_calls']:7d} {d['eval_toks']:8d} {d['eval_toks']/ec:6.2f} | {d['win_per_eval']:7d} {d['win_chunk64_aligned']:7d} {d['win_chunk64_slide16']:7d} {d['win_per_eval']/max(1,d['win_chunk64_slide16']):5.2f}x")

print("\n--- B. wf_eval_expr Length Distribution (% of calls) ---")
print(f"{'corpus':8s} {'<=1':>6s} {'2-3':>6s} {'4-5':>6s} {'6-8':>6s} {'9-15':>6s} {'16-31':>6s} {'32-63':>6s} {'>=64':>6s} | {'<=15%':>6s}")
for c in corpora:
    d = data[c]
    ec = max(1, d["eval_calls"])
    hs = [100.0 * d[f"eval_len_hist_{i}"] / ec for i in range(8)]
    le15 = sum(hs[:5])
    print(f"{c:8s} " + " ".join(f"{x:5.1f}%" for x in hs) + f" | {le15:5.1f}%")

print("\n--- C. Member Chains & Prospective Tiers (% of eval_calls / % of eval_toks) ---")
print(f"{'corpus':8s} {'memOps':>7s} {'fastCh':>7s} {'c1/c2/c3+':>15s} {'startM%':>7s} {'anyM%':>6s} | {'S0':>5s} {'S1_M':>5s} {'S2_Ma':>5s} {'S3_cp':>5s} {'S4_bn':>5s} {'S5_ab':>5s} {'S6_un':>5s} {'S7<=16':>6s} {'S7>16':>5s} | {'S1-6%':>6s} {'Tr16%':>6s} {'Tr64%':>6s} {'Tok64%':>6s}")
for c in corpora:
    d = data[c]
    ec = max(1, d["eval_calls"])
    et = max(1, d["eval_toks"])
    s16 = d["tier_s1_pure_member"]+d["tier_s2_member_assign"]+d["tier_s3_simple_cmp"]+d["tier_s4_simple_binop"]+d["tier_s5_assign_binop"]+d["tier_s6_simple_unary"]
    tr16 = d["tier_s0_single_atom"] + s16 + d["tier_s7_tree_le16"]
    tr64 = tr16 + d["tier_s7_tree_17_64"]
    ch = f"{d['member_chains_len1']}/{d['member_chains_len2']}/{d['member_chains_len3p']}"
    print(f"{c:8s} {d['member_ops_total']:7d} {d['member_ops_fast_chain']:7d} {ch:>15s} {100*d['eval_starts_member_fast']/ec:6.1f}% {100*d['eval_has_any_member']/ec:5.1f}% | "
          f"{100*d['tier_s0_single_atom']/ec:4.1f}% {100*d['tier_s1_pure_member']/ec:4.1f}% {100*d['tier_s2_member_assign']/ec:4.1f}% {100*d['tier_s3_simple_cmp']/ec:4.1f}% {100*d['tier_s4_simple_binop']/ec:4.1f}% {100*d['tier_s5_assign_binop']/ec:4.1f}% {100*d['tier_s6_simple_unary']/ec:4.1f}% {100*d['tier_s7_tree_le16']/ec:5.1f}% {100*d['tier_s7_tree_17_64']/ec:4.1f}% | "
          f"{100*s16/ec:5.1f}% {100*tr16/ec:5.1f}% {100*tr64/ec:5.1f}% {100*d['toks_tree_le64']/et:5.1f}%")

print("\n--- D. Refusal Reasons & Partial VPERMB Links in Refused Expressions ---")
for c in corpora:
    d = data[c]
    re = max(1, d["refused_evals"])
    print(f"{c:8s}: refused={d['refused_evals']} ({100*d['refused_evals']/max(1,d['eval_calls']):.1f}% calls, {100*d['refused_toks']/max(1,d['eval_toks']):.1f}% toks) | "
          f"call={100*d['ref_call']/re:.1f}% nonfast={100*d['ref_nonfast_bind']/re:.1f}% cast={100*d['ref_cast']/re:.1f}% sub={100*d['ref_subscript']/re:.1f}% sc={100*d['ref_short_circuit']/re:.1f}% rare={100*d['ref_rare_atom']/re:.1f}% inc={100*d['ref_incdec']/re:.1f}% casg={100*d['ref_compound_assign']/re:.1f}% tern={100*d['ref_ternary']/re:.1f}% gt64={100*d['ref_gt64']/re:.1f}%")
    print(f"          VPERMB links: all={d['all_vpermb_links']} (rev_ok={100*d['all_vpermb_rev_ok']/max(1,d['all_vpermb_links']):.2f}%), in_refused={d['partial_vpermb_links_in_refused']} (mem={d['partial_member_links_in_refused']}, alu/asg={d['partial_alu_assign_links_in_refused']})")

print("\n--- E. Guard Streak & Transition Analysis (#5318 check) ---")
for g in ["g_member_start", "g_simple_s1_s6", "g_tree_le16", "g_tree_le64"]:
    print(f"[{g}]")
    for c in ["sqlite3", "raddbg", "lnk", "lua33", "musl1336"]:
        d = data[c]
        ec = max(1, d["eval_calls"])
        h = d[f"{g}_hits"]
        tr = d[f"{g}_transitions"]
        st = max(1, d[f"{g}_streaks"])
        l1 = d[f"{g}_len1"]
        print(f"  {c:8s}: hit={100*h/ec:5.1f}% ({h:6d}) trans={tr:6d} ({100*tr/ec:5.1f}%/call) mean_hit_streak={h/st:4.2f} len1_share={100*l1/st:5.1f}%")
