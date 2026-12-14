import sys, re, collections
OPS = "NOP LABEL RET LEAVE_RET PUSH_R POP_R MOV_RR ADD_RR SUB_RR AND_RR OR_RR XOR_RR CMP_RR TEST_RR IMUL_RR NEG_R NOT_R SHL_CL SHR_CL SAR_CL SHL_RI SHR_RI SAR_RI MOV_RI32 ADD_RI SUB_RI AND_RI OR_RI XOR_RI CMP_RI LOAD_DISP LOAD_DISP8U LOAD_DISP8S LOAD_DISP16U LOAD_DISP16S LOAD_DISP32S STORE_DISP STORE_DISP8 STORE_DISP16 LEA_DISP LEA_RIP LOAD_RIP STORE_RIP ADD_MEM SUB_MEM AND_MEM OR_MEM XOR_MEM CMP_MEM CDQ_IDIV XOR_DIV SETCC JCC_REL32 JMP_REL32 CALL_REL32 CALL_REG MOVSXD_RR LEA_SIB ADD_MI8 MOVZX8_RR MOVSX8_RR MOVZX16_RR MOVSX16_RR IMUL_RI".split()
REG = "rax rcx rdx rbx rsp rbp rsi rdi r8 r9 r10 r11 r12 r13 r14 r15".split()
def dec_mop(m):
    f, imm = m.split(':')
    op, sz, dst, src, aux, fl = map(int, f.split('.'))
    s = "%s.%d %s,%s" % (OPS[op], 1 << sz, REG[dst], REG[src])
    if aux: s += " aux=%d" % aux
    if fl: s += " fl=%s" % ''.join(c for b, c in ((1, 'R'), (2, 'B'), (4, 'L'), (8, 'W')) if fl & b)
    if int(imm) != 0 or fl: s += " imm=%s" % imm
    return s
def dec_bind(b):
    b = int(b, 16); lo = b & 0xffffffff; ty = (lo >> 8) & 0xffffff
    fl = lo & 0xf0; reg = lo & 15
    return "reg=%s fl=%02x ty=%06x hi=%d" % (REG[reg], fl, ty, (b >> 32) if (b >> 32) < 2**31 else (b >> 32) - 2**32)
units = []
lines = open(sys.argv[1]).read().split('\n')
i = 0
while i + 2 < len(lines):
    h = lines[i].split(' ', 6)
    if len(h) == 7 and lines[i + 1].startswith(' T') and lines[i + 2].startswith(' M'):
        units.append((h[0], int(h[1]), int(h[2]), int(h[3]), int(h[4]), int(h[5]), h[6], lines[i + 1][3:].split(), lines[i + 2][3:].split()))
        i += 3
    else:
        i += 1
rx = re.compile(sys.argv[2])
maxn = int(sys.argv[3]) if len(sys.argv) > 3 else 5
per_shape = int(sys.argv[4]) if len(sys.argv) > 4 else 2
shown = collections.Counter(); cnt = collections.Counter(); cyc = collections.Counter()
sel = [u for u in units if rx.match(u[6])]
for u in sel: cnt[u[6]] += 1; cyc[u[6]] += u[1]
print("matching units %d, shapes %d, cycles %.2fM" % (len(sel), len(cnt), sum(cyc.values()) / 1e6))
top = [s for s, _ in cyc.most_common(maxn)]
for s in top:
    print("== %s  x%d  %.1fK cyc" % (s, cnt[s], cyc[s] / 1e3))
    k = 0
    for u in sel:
        if u[6] != s: continue
        k += 1
        if k > per_shape: break
        toks = []
        for t in u[7]:
            p = t.split(':')
            if len(p) == 3: toks.append("id%s{%s}" % (p[1], dec_bind(p[2])))
            else: toks.append("k%s:%s" % (p[0], p[1]))
        print("   st255=%d top=%d toks: %s" % (u[4], u[5], ' '.join(toks)))
        print("   %s" % u[8][0], u[8][1])
        for m in u[8][2:]:
            print("      " + dec_mop(m))
