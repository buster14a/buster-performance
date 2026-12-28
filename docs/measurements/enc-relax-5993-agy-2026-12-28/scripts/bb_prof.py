import os
#!/usr/bin/env python3
"""Exact basic-block dynamic instruction & memory-traffic profiler for unmodified -O3 x86-64/AVX-512 assembly."""
import re
import subprocess
import sys
import tempfile
from pathlib import Path

TARGET_PREFIXES = ("wf_opt_enc_",)

def parse_mem_info(insn: str):
    """Return (reads, read_bytes, writes, write_bytes, is_rsp, is_vec, is_branch, is_call, is_gather, is_perm, is_comp)."""
    parts = insn.split(None, 1)
    mnem = parts[0]
    ops_str = parts[1] if len(parts) > 1 else ""
    is_vec = mnem.startswith(("v", "k"))
    is_call = mnem.startswith("call")
    is_branch = bool(re.match(r"^(j[a-z]+|ret|call)", mnem))
    is_gather = "gather" in mnem
    is_perm = "vperm" in mnem or "vpshuf" in mnem
    is_comp = "compress" in mnem

    # Split operands outside parentheses
    toks, depth, buf = [], 0, []
    for ch in ops_str:
        if ch == "(":
            depth += 1
        elif ch == ")":
            depth -= 1
        if ch == "," and depth == 0:
            toks.append("".join(buf).strip())
            buf = []
        else:
            buf.append(ch)
    if buf:
        toks.append("".join(buf).strip())

    # Determine operand width in bytes from register/mnemonic
    def infer_width():
        if "%zmm" in ops_str or "zmmword" in ops_str:
            return 64
        if "%ymm" in ops_str or "ymmword" in ops_str:
            return 32
        if "%xmm" in ops_str or "xmmword" in ops_str:
            return 16
        if mnem.endswith("q") or "%r" in ops_str:
            # careful: movzbl (%rax), %eax has %r in address!
            pass
        if mnem in ("pushq", "popq", "callq", "retq"):
            return 8
        # Check explicit AT&T size suffixes
        if re.match(r"^(v?movdqu|v?movdqa|v?movaps|v?movups|v?movdqa64|v?movdqa32|v?movdqu8|v?movdqu16|v?movdqu32|v?movdqu64)$", mnem):
            return 64 if "%zmm" in ops_str else (32 if "%ymm" in ops_str else 16)
        if re.search(r"\{1to16\}|\{1to8\}|\{1to4\}", ops_str):
            return 4 if "32" in mnem or "ss" in mnem or "ps" in mnem else 8
        if re.match(r"^(movzbl|movsbl|movb|cmpb|testb|addb|subb|orb|andb|xorb|set)", mnem):
            return 1
        if re.match(r"^(movzwl|movswl|movw|cmpw|testw|addw|subw|orw|andw|xorw|kmovw)", mnem):
            return 2
        if re.match(r"^(movl|cmpl|testl|addl|subl|orl|andl|xorl|imull|shll|shrl|sarl|vmovd|vpbroadcastd|kmovd)", mnem):
            return 4
        if re.match(r"^(movq|cmpq|testq|addq|subq|orq|andq|xorq|imulq|shlq|shrq|sarq|vmovq|vpbroadcastq|kmovq|popcntq|tzcntq|pdepq)", mnem):
            return 8
        if mnem.startswith("vpmovzxbd") or mnem.startswith("vpmovsxbd"):
            return 16 if "%zmm" in ops_str else 8
        if mnem.startswith("vpmovzxdq"):
            return 32 if "%zmm" in ops_str else 16
        if mnem.startswith("vpbroadcastb"):
            return 1
        if mnem.startswith("vpbroadcastw"):
            return 2
        if mnem.startswith("vbroadcasti32x4"):
            return 16
        return 8

    reads = read_bytes = writes = write_bytes = 0
    is_rsp = False

    if mnem.startswith("push"):
        writes, write_bytes, is_rsp = 1, 8, True
    elif mnem.startswith("pop"):
        reads, read_bytes, is_rsp = 1, 8, True
    elif mnem.startswith("call"):
        writes, write_bytes, is_rsp = 1, 8, True
    elif mnem.startswith("ret"):
        reads, read_bytes, is_rsp = 1, 8, True
    elif mnem.startswith("lea") or mnem.startswith("nop") or mnem.startswith("prefetch"):
        pass
    elif is_gather:
        # 16 x 4B gather
        reads, read_bytes = 16, 64
    else:
        w = infer_width()
        # Check memory operands
        mem_idxs = [i for i, t in enumerate(toks) if "(" in t]
        for idx in mem_idxs:
            t = toks[idx]
            if "%rsp" in t or "%rbp" in t:
                is_rsp = True
            is_dst = (idx == len(toks) - 1) and not re.match(r"^(cmp|test|vpcmp|vptest|ucomi|comi|bt)", mnem)
            if is_dst:
                if mnem.startswith(("mov", "vmov", "kmov", "set", "vpcompress")):
                    writes += 1
                    write_bytes += w
                else:
                    # RMW memory op
                    reads += 1
                    read_bytes += w
                    writes += 1
                    write_bytes += w
            else:
                reads += 1
                read_bytes += w

    return (reads, read_bytes, writes, write_bytes, is_rsp, is_vec, is_branch, is_call, is_gather, is_perm, is_comp)


def instrument_and_run(asm_path: str, clang: str, replay_args: list[str], label: str):
    lines = Path(asm_path).read_text().splitlines()
    out_lines = []
    bbs = []  # list of dict(id, func, label, insns, vec, rd, rd_b, wr, wr_b, rsp_rd, rsp_wr, br, call, gath, perm, comp, call_targets)
    cur_func = None
    cur_bb = None
    in_text = False

    def start_bb(func, lbl):
        nonlocal cur_bb
        bb = {
            "id": len(bbs), "func": func, "label": lbl,
            "insns": 0, "vec": 0, "rd": 0, "rd_b": 0, "wr": 0, "wr_b": 0,
            "rsp_refs": 0, "br": 0, "call": 0, "gath": 0, "perm": 0, "comp": 0,
            "calls": []
        }
        bbs.append(bb)
        cur_bb = bb
        return [
            f"\tleaq -128(%rsp), %rsp",
            f"\tpushfq",
            f"\tincq __wf_bb_cnt+{bb['id']*8}(%rip)",
            f"\tpopfq",
            f"\tleaq 128(%rsp), %rsp",
        ]

    for line in lines:
        s = line.strip()
        if s.startswith(".section") or s in (".text", ".rodata", ".data", ".bss"):
            in_text = (s == ".text") or (".text" in s)
            cur_func = None
            cur_bb = None
            out_lines.append(line)
            continue

        # Check function start
        m_fn = re.match(r"^([A-Za-z_][A-Za-z0-9_]*):(?:\s*#.*)?$", s)
        if in_text and m_fn and not s.startswith(".L"):
            fname = m_fn.group(1)
            out_lines.append(line)
            if fname.startswith(TARGET_PREFIXES):
                cur_func = fname
                out_lines.extend(start_bb(fname, fname))
            else:
                cur_func = None
                cur_bb = None
            continue

        if cur_func is not None:
            if s.startswith(".cfi_endproc") or s.startswith(".Lfunc_end"):
                cur_func = None
                cur_bb = None
                out_lines.append(line)
                continue
            m_bb = re.match(r"^(\.LBB[0-9_]+):(?:\s*#.*)?$", s)
            if m_bb:
                out_lines.append(line)
                out_lines.extend(start_bb(cur_func, m_bb.group(1)))
                continue
            # If previous instruction was a conditional branch and no label appeared, start fall-through BB
            code = s.split("#", 1)[0].strip()
            if code and not code.startswith(".") and not code.endswith(":"):
                if cur_bb is None:
                    out_lines.extend(start_bb(cur_func, f"{cur_func}_ft_{len(bbs)}"))
                out_lines.append(line)
                rd, rd_b, wr, wr_b, is_rsp, is_vec, is_br, is_call, is_gath, is_perm, is_comp = parse_mem_info(code)
                cur_bb["insns"] += 1
                cur_bb["vec"] += int(is_vec)
                cur_bb["rd"] += rd
                cur_bb["rd_b"] += rd_b
                cur_bb["wr"] += wr
                cur_bb["wr_b"] += wr_b
                cur_bb["rsp_refs"] += int(is_rsp)
                cur_bb["br"] += int(is_br)
                cur_bb["call"] += int(is_call)
                cur_bb["gath"] += int(is_gath)
                cur_bb["perm"] += int(is_perm)
                cur_bb["comp"] += int(is_comp)
                if is_call:
                    cur_bb["calls"].append(code)
                mnem0 = code.split(None, 1)[0]
                if mnem0.startswith("j") or mnem0.startswith("ret"):
                    cur_bb = None
            else:
                out_lines.append(line)
        else:
            out_lines.append(line)

    n_bbs = len(bbs)
    # Add BSS array + destructor C file to dump exact counts
    out_lines.append("\t.bss")
    out_lines.append("\t.globl __wf_bb_cnt")
    out_lines.append("\t.p2align 6")
    out_lines.append("__wf_bb_cnt:")
    out_lines.append(f"\t.zero {n_bbs * 8}")

    with tempfile.TemporaryDirectory() as td:
        inst_s = Path(td) / "inst.s"
        dump_c = Path(td) / "dump.c"
        out_bin = Path(td) / "prof_bin"
        counts_txt = Path(td) / "counts.txt"
        inst_s.write_text("\n".join(out_lines) + "\n")
        dump_c.write_text(f"""
#include <stdio.h>
#include <stdint.h>
extern uint64_t __wf_bb_cnt[{n_bbs}];
__attribute__((destructor)) static void dump_bb(void) {{
    FILE* f = fopen("{counts_txt}", "w");
    if (!f) return;
    for (int i = 0; i < {n_bbs}; i++) fprintf(f, "%llu\\n", (unsigned long long)__wf_bb_cnt[i]);
    fclose(f);
}}
""")
        subprocess.run([clang, "-O2", str(inst_s), str(dump_c), "-o", str(out_bin)], check=True)
        res = subprocess.run([str(out_bin)] + replay_args, capture_output=True, text=True, check=True)
        cnts = [int(x) for x in counts_txt.read_text().splitlines()]

    # Aggregate by function
    # Extract op_count from output
    m_ops = re.search(r"ops=(\d+)", res.stdout)
    ops = int(m_ops.group(1)) if m_ops else 1
    by_fn = {}
    tot = {k: 0 for k in ("insns", "vec", "rd", "rd_b", "wr", "wr_b", "rsp_refs", "br", "call", "gath", "perm", "comp")}
    ext_calls = {}
    for bb, c in zip(bbs, cnts):
        if c == 0:
            continue
        fn = bb["func"]
        d = by_fn.setdefault(fn, {k: 0 for k in tot})
        for k in tot:
            d[k] += bb[k] * c
            tot[k] += bb[k] * c
        for tgt in bb["calls"]:
            ext_calls[tgt] = ext_calls.get(tgt, 0) + c

    print(f"=== EXACT -O3 Dynamic Profile: {label} (ops={ops}) ===")
    print(f"{'Function':26s} {'Insns':>10s} {'Insn/op':>8s} {'Vec':>9s} {'LdOps':>9s} {'StOps':>9s} {'RdMB':>7s} {'WrMB':>7s} {'RspRef':>8s} {'Br/J':>8s} {'Perm':>8s} {'Comp':>8s} {'Gath':>7s}")
    for fn, d in sorted(by_fn.items(), key=lambda kv: -kv[1]["insns"]):
        print(f"{fn:26s} {d['insns']:10d} {d['insns']/ops:8.2f} {d['vec']:9d} {d['rd']:9d} {d['wr']:9d} {d['rd_b']/1e6:7.2f} {d['wr_b']/1e6:7.2f} {d['rsp_refs']:8d} {d['br']:8d} {d['perm']:8d} {d['comp']:8d} {d['gath']:7d}")
    print("-" * 136)
    print(f"{'TOTAL':26s} {tot['insns']:10d} {tot['insns']/ops:8.2f} {tot['vec']:9d} {tot['rd']:9d} {tot['wr']:9d} {tot['rd_b']/1e6:7.2f} {tot['wr_b']/1e6:7.2f} {tot['rsp_refs']:8d} {tot['br']:8d} {tot['perm']:8d} {tot['comp']:8d} {tot['gath']:7d}")
    print(f"Memory traffic per op: Read={tot['rd_b']/ops:.1f} B/op, Write={tot['wr_b']/ops:.1f} B/op, Total={(tot['rd_b']+tot['wr_b'])/ops:.1f} B/op")
    if ext_calls:
        print("External/internal calls inside wf_opt_enc_*:", ", ".join(f"{k} x{v}" for k, v in sorted(ext_calls.items(), key=lambda kv: -kv[1])))
    top_n = int(os.environ.get("BB_TOP", "0"))
    if top_n > 0:
        ranked = sorted(((bb["insns"]*c, c, bb) for bb, c in zip(bbs, cnts) if c > 0), key=lambda x: -x[0])[:top_n]
        print(f"Top {top_n} hottest BBs:")
        for tot_i, c, bb in ranked:
            print(f"  {tot_i:9d} ({100.0*tot_i/max(tot['insns'],1):5.1f}%) cnt={c:7d} len={bb['insns']:4d} rsp={bb['rsp_refs']*c:7d} {bb['func']}::{bb['label']}")
    print()

if __name__ == "__main__":
    asm = sys.argv[1]
    clang = sys.argv[2]
    label = sys.argv[3]
    instrument_and_run(asm, clang, sys.argv[4:], label)
