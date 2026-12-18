#!/usr/bin/env python3
"""Measure exact ELF .text bytes and pushed/unused callee-saved register counts across object files."""
import os
import re
import subprocess
import sys

REGS = ["rbx", "r12", "r13", "r14", "r15"]
ALIAS = {
    "rbx": ["rbx", "ebx", "bx", "bl", "bh"],
    "r12": ["r12", "r12d", "r12w", "r12b"],
    "r13": ["r13", "r13d", "r13w", "r13b"],
    "r14": ["r14", "r14d", "r14w", "r14b"],
    "r15": ["r15", "r15d", "r15w", "r15b"],
}
PAT = {r: re.compile(r"%(" + "|".join(ALIAS[r]) + r")\b") for r in REGS}
RELOAD_RE = re.compile(r"mov\s+-0x[0-9a-f]+\(%rbp\),%(rbx|r12|r13|r14|r15)$")


def text_bytes_of(paths):
    total = 0
    for p in paths:
        out = subprocess.check_output(["readelf", "-SW", p], text=True)
        for line in out.splitlines():
            m = re.search(r"\.text\s+PROGBITS\s+[0-9a-f]+\s+[0-9a-f]+\s+([0-9a-f]+)", line)
            if m:
                total += int(m.group(1), 16)
                break
    return total


def analyze_disasm(paths):
    funcs_total = 0
    funcs_with_unused = 0
    pushed_total = 0
    unused_total = 0
    reloads_total = 0
    chunk = 200
    for start in range(0, len(paths), chunk):
        batch = paths[start:start + chunk]
        proc = subprocess.Popen(
            ["objdump", "-d", "--no-show-raw-insn"] + batch,
            stdout=subprocess.PIPE,
            text=True,
        )
        cur_ins = None

        def flush(ins):
            nonlocal funcs_total, funcs_with_unused, pushed_total, unused_total, reloads_total
            if ins is None:
                return
            funcs_total += 1
            pushes = []
            i = 0
            if len(ins) >= 2 and ins[0].startswith("push") and "%rbp" in ins[0]:
                i = 2
                while i < len(ins) and ins[i].startswith("push"):
                    parts = ins[i].split("%")
                    if len(parts) >= 2 and parts[1] in REGS:
                        pushes.append(parts[1])
                        i += 1
                    else:
                        break
            body = ins[i:]
            keep = []
            n = len(body)
            for k, s in enumerate(body):
                if RELOAD_RE.match(s):
                    j = k + 1
                    while j < n and RELOAD_RE.match(body[j]):
                        j += 1
                    if j < n and body[j].startswith("leave"):
                        reloads_total += 1
                        continue
                keep.append(s)
            if not pushes:
                return
            text = "\n".join(keep)
            unused = [r for r in pushes if not PAT[r].search(text)]
            pushed_total += len(pushes)
            unused_total += len(unused)
            if unused:
                funcs_with_unused += 1

        for line in proc.stdout:
            if line.endswith(":\n") and re.match(r"^[0-9a-f]+ <.+>:$", line[:-1]):
                flush(cur_ins)
                cur_ins = []
                continue
            m = re.match(r"^\s+[0-9a-f]+:\s+(.*)$", line)
            if m and cur_ins is not None:
                cur_ins.append(re.sub(r"^rex(\.\w+)?\s+", "", m.group(1).strip()))
        flush(cur_ins)
        rc = proc.wait()
        if rc != 0:
            raise RuntimeError(f"objdump exited {rc}")
    return funcs_total, funcs_with_unused, pushed_total, unused_total, reloads_total


def main():
    args = sys.argv[1:]
    header = False
    label = ""
    paths = []
    i = 0
    while i < len(args):
        if args[i] == "--header":
            header = True
            i += 1
        elif args[i] == "--label":
            label = args[i + 1]
            i += 2
        elif args[i] == "--list":
            with open(args[i + 1]) as f:
                paths.extend(l.strip() for l in f if l.strip())
            i += 2
        else:
            paths.append(args[i])
            i += 1
    if header:
        print("label\tobjs\ttext_bytes\tfuncs\tfuncs_unused\tpushed\treloads\tunused_pushes")
    tb = text_bytes_of(paths)
    ft, fu, pt, ut, rt = analyze_disasm(paths)
    print(f"{label}\t{len(paths)}\t{tb}\t{ft}\t{fu}\t{pt}\t{rt}\t{ut}")


if __name__ == "__main__":
    main()
