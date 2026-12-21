#!/usr/bin/env python3
# prep.py BINARY OUT.tab OUT.txt
# One record per instruction of BINARY's executable sections, for step.c: boundaries from llvm-objdump (LLVM's own
# decoder, so no desynchronisation), operands and register read/write sets from capstone.
import re
import struct
import subprocess
import sys

import capstone
from capstone import x86_const as X

binary, out_tab, out_txt = sys.argv[1], sys.argv[2], sys.argv[3]
PARTIAL = len(sys.argv) > 4 and sys.argv[4] == "--partial"

GPR = ["rax", "rcx", "rdx", "rbx", "rsp", "rbp", "rsi", "rdi", "r8", "r9", "r10", "r11", "r12", "r13", "r14", "r15"]
names = {}
for i, r in enumerate(GPR):
    if i < 4:
        b = r[1]
        for n in (r, "e" + b + "x", b + "x", b + "l", b + "h"):
            names[n] = i
    elif i < 8:
        b = r[1:]
        for n in (r, "e" + b, b, b + "l"):
            names[n] = i
    else:
        for n in (r, r + "d", r + "w", r + "b"):
            names[n] = i

md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
md.detail = True

F_COND, F_CALL, F_RET, F_IJMP, F_PUSH, F_POP, F_WFLAGS, F_RFLAGS, F_LOAD, F_STORE, F_UNDEC, F_JMP, F_ICALL, F_VSIB, F_FUNC, F_PUREMOV = [1 << i for i in range(16)]
PURE = {"mov", "movabs", "movq", "movd", "movaps", "movups", "movdqa", "movdqu", "vmovdqa", "vmovdqu", "vmovdqa32", "vmovdqa64", "vmovdqu8", "vmovdqu16", "vmovdqu32", "vmovdqu64", "vmovaps", "vmovups", "vmovq", "vmovd", "kmovb", "kmovw", "kmovd", "kmovq"}
EXTEND = {"movzx", "movsx", "movsxd"}
SLOW3 = {"imul", "mul", "mulx", "pext", "pdep", "crc32"}

def gmask(md_, regs):
    m = 0
    for r in regs:
        n = md_.reg_name(r)
        if n in names:
            m |= 1 << names[n]
    return m

dis = subprocess.run(["llvm-objdump", "-d", "--no-leading-headers", binary], capture_output=True, text=True, check=True).stdout
records = []
func = ""
funcs = []
new_func = False
for line in dis.splitlines():
    if line.endswith(">:") and line[:1] in "0123456789abcdef":
        func = line.split("<", 1)[1][:-2]
        funcs.append(func)
        new_func = True
        continue
    if not line.startswith("  ") or ": " not in line or "\t" not in line:
        continue
    head, rest = line.split(": ", 1)
    try:
        addr = int(head.strip(), 16)
    except ValueError:
        continue
    parts = rest.split("\t")
    try:
        raw = bytes.fromhex(parts[0].replace(" ", ""))
    except ValueError:
        continue
    text = " ".join(parts[1:]).strip()
    flags = 0
    if new_func:
        flags |= F_FUNC
        new_func = False
    base = 255
    index = 255
    scale = 0
    disp = 0
    size = 0
    rmask = 0
    wmask = 0
    target = 0
    lat = 1
    insns = list(md.disasm(raw, addr))
    if len(insns) != 1 or insns[0].size != len(raw):
        flags |= F_UNDEC
    else:
        ins = insns[0]
        mn = ins.mnemonic
        rr, ww = ins.regs_access()
        rmask = gmask(ins, rr)
        wmask = gmask(ins, ww)
        if PARTIAL:
            # a write of an 8- or 16-bit register keeps the rest of it: the old value is an input
            for r in ww:
                n = ins.reg_name(r)
                if n in names and n not in GPR and not (n.startswith("e") or n.endswith("d")):
                    rmask |= 1 << names[n]
        ef = ins.eflags if hasattr(ins, "eflags") else 0
        mod = (X.X86_EFLAGS_MODIFY_CF | X.X86_EFLAGS_MODIFY_ZF | X.X86_EFLAGS_MODIFY_SF | X.X86_EFLAGS_MODIFY_OF | X.X86_EFLAGS_MODIFY_PF | X.X86_EFLAGS_MODIFY_AF
               | X.X86_EFLAGS_RESET_CF | X.X86_EFLAGS_RESET_OF | X.X86_EFLAGS_RESET_SF | X.X86_EFLAGS_RESET_ZF | X.X86_EFLAGS_SET_CF | X.X86_EFLAGS_SET_ZF)
        tst = X.X86_EFLAGS_TEST_CF | X.X86_EFLAGS_TEST_ZF | X.X86_EFLAGS_TEST_SF | X.X86_EFLAGS_TEST_OF | X.X86_EFLAGS_TEST_PF
        if ef & mod:
            flags |= F_WFLAGS
        if ef & tst:
            flags |= F_RFLAGS
        groups = ins.groups
        is_jump = X.X86_GRP_JUMP in groups
        is_call = X.X86_GRP_CALL in groups
        is_ret = X.X86_GRP_RET in groups
        ops = ins.operands
        if is_ret:
            flags |= F_RET
        elif is_call:
            flags |= F_CALL
            if ops and ops[0].type == X.X86_OP_IMM:
                target = ops[0].imm
            else:
                flags |= F_ICALL
        elif is_jump:
            if ops and ops[0].type == X.X86_OP_IMM:
                target = ops[0].imm
                if mn == "jmp":
                    flags |= F_JMP
                else:
                    flags |= F_COND
            else:
                flags |= F_IJMP
        if mn.startswith("push"):
            flags |= F_PUSH
        if (mn.startswith("pop") and not mn.startswith("popcnt")) or mn == "leave":
            flags |= F_POP
        if mn in ("xor", "sub", "sbb") and len(ops) == 2 and ops[0].type == X.X86_OP_REG and ops[1].type == X.X86_OP_REG and ops[0].reg == ops[1].reg:
            rmask = 0
        skip_mem = mn in ("lea", "nop") or mn.startswith("prefetch")
        has_mem = any(op.type == X.X86_OP_MEM for op in ops) and not skip_mem
        has_imm = any(op.type == X.X86_OP_IMM for op in ops)
        if mn in SLOW3:
            lat = 3
        elif mn in ("div", "idiv"):
            lat = 14
        elif mn in PURE or mn in EXTEND:
            lat = 0 if (has_mem or mn == "mov") else 1
        if mn in PURE and has_mem and not has_imm and len(ops) == 2:
            flags |= F_PUREMOV
        for op in ops:
            if op.type == X.X86_OP_MEM and not skip_mem:
                m = op.mem
                size = op.size
                disp = m.disp
                scale = m.scale
                if m.base:
                    bn = ins.reg_name(m.base)
                    if bn == "rip":
                        base = 16
                        disp = addr + len(raw) + m.disp
                    elif bn in names:
                        base = names[bn]
                    else:
                        base = 254
                if m.index:
                    inn = ins.reg_name(m.index)
                    if inn in names:
                        index = names[inn]
                    else:
                        index = 254
                        flags |= F_VSIB
                if m.segment:
                    base = 254
                acc = op.access
                if is_call or is_jump:
                    flags |= F_LOAD
                else:
                    if acc & capstone.CS_AC_READ:
                        flags |= F_LOAD
                    if acc & capstone.CS_AC_WRITE:
                        flags |= F_STORE
                    if acc == 0 or mn[0] in "vk":
                        # capstone gives no (or a wrong) direction for most AVX-512 forms: take it from the AT&T text,
                        # where the destination is the last operand
                        last = text.rsplit(", ", 1)[-1] if ", " in text else text.split(None, 1)[-1]
                        last = re.sub(r"\{.*", "", last).strip()
                        last_is_mem = "(" in last or re.fullmatch(r"-?0x[0-9a-f]+|\d+", last) is not None
                        read_only = mn.startswith(("cmp", "test", "vpcmp", "vptest", "vcomis", "vucomis", "comis", "ucomis", "bt", "kortest", "ktest", "vcmp"))
                        flags &= ~(F_LOAD | F_STORE)
                        flags |= F_STORE if (last_is_mem and not read_only) else F_LOAD
    records.append((addr, len(raw), flags, base, index, scale, size, rmask, wmask, disp, target, len(funcs) - 1, text, lat))

with open(out_tab, "wb") as f:
    f.write(struct.pack("<Q", len(records)))
    for r in records:
        f.write(struct.pack("<QIIBBBBHHqQII", r[0], r[1], r[2], r[3], r[4], r[5], min(r[6], 255), r[7], r[8], r[9], r[10], r[11], r[13]))
with open(out_txt, "w") as f:
    for r in records:
        f.write("%x\t%d\t%x\t%s\t%s\n" % (r[0], r[1], r[2], funcs[r[11]], r[12]))
und = sum(1 for r in records if r[2] & F_UNDEC)
print("instructions", len(records), "functions", len(funcs), "undecoded by capstone", und)
