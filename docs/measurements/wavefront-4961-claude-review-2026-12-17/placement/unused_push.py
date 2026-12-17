import re, sys
# For each function in objdump -d output: the callee-saved registers its prologue pushes, and whether
# the body names each one anywhere other than the prologue push and the epilogue reload before leave.
regs = ["rbx", "r12", "r13", "r14", "r15"]
alias = {
    "rbx": ["rbx", "ebx", "bx", "bl", "bh"],
    "r12": ["r12", "r12d", "r12w", "r12b"],
    "r13": ["r13", "r13d", "r13w", "r13b"],
    "r14": ["r14", "r14d", "r14w", "r14b"],
    "r15": ["r15", "r15d", "r15w", "r15b"],
}
pat = {r: re.compile(r"%(" + "|".join(alias[r]) + r")\b") for r in regs}
funcs = []
cur = None
for line in open(sys.argv[1]):
    m = re.match(r"^[0-9a-f]+ <(.+)>:$", line)
    if m:
        cur = [m.group(1), []]
        funcs.append(cur)
        continue
    m = re.match(r"^\s+[0-9a-f]+:\s+(.*)$", line)
    if m and cur is not None:
        cur[1].append(re.sub(r"^rex(\.\w+)?\s+", "", m.group(1).strip()))
pushed_total = 0
unused_total = 0
fn_unused = 0
for name, ins in funcs:
    pushes = []
    i = 0
    # prologue: push rbp; mov rsp,rbp; push callee regs...
    if len(ins) >= 2 and ins[0].startswith("push") and "%rbp" in ins[0]:
        i = 2
        while i < len(ins) and ins[i].startswith("push"):
            r = ins[i].split("%")[1]
            if r in regs:
                pushes.append(r)
            i += 1
    if not pushes:
        continue
    body = []
    for k, s in enumerate(ins[i:]):
        body.append(s)
    # drop reloads: mov -X(%rbp),%reg directly before leave or before another such reload
    keep = []
    for k, s in enumerate(body):
        m = re.match(r"mov\s+-0x[0-9a-f]+\(%rbp\),%(rbx|r12|r13|r14|r15)$", s)
        if m:
            j = k + 1
            while j < len(body) and re.match(r"mov\s+-0x[0-9a-f]+\(%rbp\),%(rbx|r12|r13|r14|r15)$", body[j]):
                j += 1
            if j < len(body) and body[j].startswith("leave"):
                continue
        keep.append(s)
    text = "\n".join(keep)
    unused = [r for r in pushes if not pat[r].search(text)]
    pushed_total += len(pushes)
    unused_total += len(unused)
    if unused:
        fn_unused += 1
print("functions with pushes %d, pushed callee registers %d, never named in the body %d in %d functions" % (sum(1 for f in funcs if True), pushed_total, unused_total, fn_unused))
