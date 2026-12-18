#!/usr/bin/env python3
import bisect, re, subprocess, sys
bin_path, out_path = sys.argv[1], sys.argv[2]
dis_out = subprocess.check_output(["objdump", "-d", "--no-show-raw-insn", bin_path], text=True)
asm_addrs = []
asm_by_addr = {}
for line in dis_out.splitlines():
    m = re.match(r'\s+([0-9a-f]+):\s+(.*)', line)
    if m:
        a = int(m.group(1), 16)
        asm_addrs.append(a)
        asm_by_addr[a] = m.group(2).strip()
BRANCH_RE = re.compile(r'^(j[a-z]+|call|ret|loop|bnd\s+j|notrack\s+j)')
def norm_pc(a):
    ins = asm_by_addr.get(a, "")
    if BRANCH_RE.match(ins):
        return a
    i = bisect.bisect_right(asm_addrs, a)
    if i < len(asm_addrs) and asm_addrs[i] - a <= 12:
        nxt = asm_addrs[i]
        if BRANCH_RE.match(asm_by_addr.get(nxt, "")):
            return nxt
    return a

tot = {}
comp_cyc = {}
tag_cyc = {}
br_ret = {}
br_misp = {}
br_misp_t = {}
br_misp_nt = {}
cur_rip = None
RE_COMP = re.compile(r'CompToRetCtr\s+(\d+)')
RE_TAG = re.compile(r'TagToRetCtr\s+(\d+)')
for line in sys.stdin:
    if line.startswith("IbsOpRip:"):
        cur_rip = int(line.split()[1], 16)
    elif line.startswith("ibs_op_data:") and cur_rip is not None:
        if 0x400000 <= cur_rip < 0x900000:
            tot[cur_rip] = tot.get(cur_rip, 0) + 1
            mc = RE_COMP.search(line)
            if mc:
                comp_cyc[cur_rip] = comp_cyc.get(cur_rip, 0) + int(mc.group(1))
            mt = RE_TAG.search(line)
            if mt:
                tag_cyc[cur_rip] = tag_cyc.get(cur_rip, 0) + int(mt.group(1))
            if "BrnRet 1" in line:
                npc = norm_pc(cur_rip)
                br_ret[npc] = br_ret.get(npc, 0) + 1
                if "OpBrnMisp 1" in line:
                    br_misp[npc] = br_misp.get(npc, 0) + 1
                    if "OpBrnTaken 1" in line:
                        br_misp_t[npc] = br_misp_t.get(npc, 0) + 1
                    else:
                        br_misp_nt[npc] = br_misp_nt.get(npc, 0) + 1
        cur_rip = None
all_pcs = set(tot.keys()) | set(br_ret.keys()) | set(br_misp.keys())
with open(out_path, "w") as f:
    f.write("pc\tibs_tot\tcomp_cyc\ttag_cyc\tbr_ret\tbr_misp\tbr_misp_taken\tbr_misp_nt\n")
    for pc in sorted(all_pcs, key=lambda x: (-br_misp.get(x, 0), -tot.get(x, 0))):
        f.write(f"0x{pc:x}\t{tot.get(pc,0)}\t{comp_cyc.get(pc,0)}\t{tag_cyc.get(pc,0)}\t{br_ret.get(pc,0)}\t{br_misp.get(pc,0)}\t{br_misp_t.get(pc,0)}\t{br_misp_nt.get(pc,0)}\n")
print(f"IBS parsed: total_uops={sum(tot.values())} comp_cyc={sum(comp_cyc.values())} tag_cyc={sum(tag_cyc.values())} br_ret={sum(br_ret.values())} br_misp={sum(br_misp.values())}")
