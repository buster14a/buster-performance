#!/usr/bin/env python3
"""Summarize Part 1 perf attribution (cyc/ins/rdx/ibs1) and 7-corpus mop-opcode/shape census."""
import json, os, sys

base = os.path.expanduser("~/buster-fast-bench/census-5484-v4c-direct-lut/out/part1")
corpora = ["sqlite3", "shell", "lua33", "musl1336", "radbin", "lnk", "raddbg"]

OP_NAMES = [
    "NOP","LABEL","RET","LEAVE_RET","PUSH_R","POP_R","MOV_RR","ADD_RR",
    "SUB_RR","AND_RR","OR_RR","XOR_RR","CMP_RR","TEST_RR","IMUL_RR","NEG_R",
    "NOT_R","SHL_CL","SHR_CL","SAR_CL","SHL_RI","SHR_RI","SAR_RI","MOV_RI32",
    "ADD_RI","SUB_RI","AND_RI","OR_RI","XOR_RI","CMP_RI","LOAD_DISP","LOAD_DISP8U",
    "LOAD_DISP8S","LOAD_DISP16U","LOAD_DISP16S","LOAD_DISP32S","STORE_DISP","STORE_DISP8",
    "STORE_DISP16","LEA_DISP","LEA_RIP","LOAD_RIP","STORE_RIP","ADD_MEM","SUB_MEM",
    "AND_MEM","OR_MEM","XOR_MEM","CMP_MEM","CDQ_IDIV","XOR_DIV","SETCC","JCC_REL32",
    "JMP_REL32","CALL_REL32","CALL_REG","MOVSXD_RR","LEA_SIB","ADD_MI8","MOVZX8_RR",
    "MOVSX8_RR","MOVZX16_RR","MOVSX16_RR","IMUL_RI"
]

for ev, label in [
    ("cyc", "CYCLES:U (M)"),
    ("ins", "INSTRUCTIONS:U (M)"),
    ("rdx", "L1D STORE WRITE-ALLOCATES l2_request_g1.rd_blk_x:u (M)"),
    ("ibs1", "ZERO-SKID IBS RETIRED OPS (scaled to insns M)"),
]:
    p = os.path.join(base, "summary", f"part1_attr_{ev}.tsv")
    print(f"\n=== {label} ===")
    rows = [l.strip().split("\t") for l in open(p)]
    hdr = rows[0]
    idx = {k: i for i, k in enumerate(hdr)}
    print(f"{'corpus':10s} {'tot_M':>7s} {'emit_fb':>7s} {'pr_ep':>6s} {'raw_c':>6s} {'mflsh':>6s} {'trim':>6s} {'retro':>6s} {'enc_v':>6s} {'enc_sr':>6s} {'sib_c':>6s} {'tpatch':>6s} {'TOT_RT':>7s} {'RT_%':>6s}")
    for r in rows[1:]:
        g = lambda b: float(r[idx[b + "_M"]])
        tot = float(r[idx["stat_total_M"]])
        ef = g("mop_pack_store_fb"); pe = g("mop_prolog_epilog_emit"); rc = g("mop_emit_raw_cold")
        mf = g("mop_maybe_flush"); tr = g("prolog_trim_5302"); rt = g("retro_sc_patch")
        evc = g("enc_flush_vec") + g("enc_flush_pad")
        esr = g("enc_flush_labels") + g("enc_flush_patches") + g("enc_flush_relocs")
        sc = g("enc_flush_sib_cold")
        tp = g("tile_branch_patch") + g("tile_fn_data_fixup") + g("tile_patch_other")
        s = ef+pe+rc+mf+tr+rt+evc+esr+sc+tp
        pct = 100.0 * s / tot if tot else 0.0
        print(f"{r[0]:10s} {tot:7.3f} {ef:7.3f} {pe:6.3f} {rc:6.3f} {mf:6.3f} {tr:6.3f} {rt:6.3f} {evc:6.3f} {esr:6.3f} {sc:6.3f} {tp:6.3f} {s:7.3f} {pct:5.2f}%")

print("\n=== 7-CORPUS MOP SHAPE & #5239/#5302 CENSUS ===")
print(f"{'corpus':9s} {'mops':>9s} {'pure<=8f':>9s} {'rare<=8':>8s} {'sib<=8':>7s} {'sib9B':>6s} {'raw':>7s} {'lbl':>7s} {'br':>7s} {'rel':>7s} {'nop':>6s} {'d0%':>5s} {'d8%':>5s} {'i8%':>5s} {'rex%':>5s} {'sibChk%':>7s} {'trimFn':>10s} {'ovw':>6s} {'ovf':>3s}")
for c in corpora:
    d = json.load(open(os.path.join(base, "census", f"{c}_mop_census.json")))
    m = d["total_mops"]
    md = max(1, d["disp0_cnt"] + d["disp8_cnt"] + d["disp32_cnt"])
    ia = max(1, d["imm8_alu_cnt"] + d["imm32_alu_cnt"])
    print(f"{c:9s} {m:9d} {100*d['pure_le8_fast']/m:8.2f}% {100*d['pure_le8_rare']/m:7.2f}% {100*d['sib_le8']/m:6.2f}% {d['sib_9b']:6d} {100*d['raw_mops']/m:6.2f}% {100*d['label_mops']/m:6.2f}% {100*d['branch_mops']/m:6.2f}% {100*d['reloc_mops']/m:6.2f}% {d['nop_mops']:6d} {100*d['disp0_cnt']/md:5.1f} {100*d['disp8_cnt']/md:5.1f} {100*d['imm8_alu_cnt']/ia:5.1f} {100*d['drop_rex_cnt']/m:5.1f} {100*d['sib_chunks16']/max(1,d['chunks16']):6.2f}% {d['trimmed_fns']:4d}/{d['total_fns']:<5d} {d['setcc_to_jcc_overwrites']:6d} {d['log_overflows']:3d}")

print("\n=== LENGTH HISTOGRAM (per emitted mop + un-split raw_call lengths) ===")
for c in corpora:
    d = json.load(open(os.path.join(base, "census", f"{c}_mop_census.json")))
    m = d["total_mops"]
    lh = d["len_hist"]
    le8 = sum(lh[1:9])
    b0 = lh[0]
    b9 = sum(lh[9:])
    rh = d["raw_call_len_hist"]
    rc_le8 = sum(rh[1:9])
    rc_9_15 = sum(rh[9:16])
    rc_gt15 = d["raw_call_gt15"]
    print(f"{c:9s}: mops={m:7d} | 0B={b0:6d} ({100*b0/m:5.2f}%) 1-8B={le8:7d} ({100*le8/m:5.2f}%) 9B(SIB)={b9:4d} ({100*b9/m:5.3f}%) | raw_calls: <=8B={rc_le8:6d}, 9-15B={rc_9_15:5d}, >15B={rc_gt15:4d}, raw_reloc={d['raw_reloc_calls']} | flushes={d['flush_calls']} tile_patches={d['tile_patch_calls']} text={d['total_text_bytes']} B")

print("\n=== TOP 18 OPCODES (sqlite3 vs raddbg) ===")
ds = json.load(open(os.path.join(base, "census", "sqlite3_mop_census.json")))
dr = json.load(open(os.path.join(base, "census", "raddbg_mop_census.json")))
ms, mr = ds["total_mops"], dr["total_mops"]
ranked = sorted(range(64), key=lambda i: -(ds["op_count"][i] + dr["op_count"][i]))
print(f"{'opcode':16s} {'sqlite3_cnt':>11s} {'sqlite3_%':>9s} {'raddbg_cnt':>11s} {'raddbg_%':>9s}")
for i in ranked[:18]:
    print(f"{OP_NAMES[i]:16s} {ds['op_count'][i]:11d} {100*ds['op_count'][i]/ms:8.2f}% {dr['op_count'][i]:11d} {100*dr['op_count'][i]/mr:8.2f}%")
print(f"{'RAW_MOP':16s} {ds['raw_mops']:11d} {100*ds['raw_mops']/ms:8.2f}% {dr['raw_mops']:11d} {100*dr['raw_mops']/mr:8.2f}%")
