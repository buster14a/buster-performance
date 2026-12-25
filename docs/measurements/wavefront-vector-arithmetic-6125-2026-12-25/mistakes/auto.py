#!/usr/bin/env python3
"""auto.py OUT SEED COUNT: single changes of operators, numbers and conditions in the lines that the branch adds to the compiler, and in the test's
reference, each built and run alone."""
import os, queue, random, re, shutil, subprocess, sys, threading, time
S = "/path/to/scratch"; TREE = "/path/to/buster"
out = open(sys.argv[1], "a"); seed = int(sys.argv[2]); count = int(sys.argv[3])
zen5 = [x for x in open(S + "/zen5.flags").read().split("\0") if x]
C = "src/buster/compiler/c_wavefront_opt_"
FILES = {C + n: None for n in ("interp.c", "ir.c", "vec.h", "verify.c", "b2_soa.c", "b2_verify.c", "b2_interp.c", "emit.c")}
FILES["tools/wavefront/wf_opt_ir_arith_test.c"] = ["wf_test_arith_form", "wf_test_shift", "wf_test_resize", "wf_test_significand", "wf_test_root", "wf_test_whole", "wf_test_arith_lane", "wf_test_arith_expect"]
def added(path):
    r = set(); d = subprocess.run(["git", "diff", "-U0", "origin/main", "--", path], cwd=TREE, capture_output=True, text=True).stdout
    for m in re.finditer(r"^@@ -\S+ \+(\d+)(?:,(\d+))? @@", d, re.M):
        a = int(m.group(1)); n = int(m.group(2) or 1); r |= set(range(a - 1, a - 1 + n))
    return r
def bodies(src, names):
    r = set(); lines = src.split("\n")
    for n in names:
        m = re.search(r"^static[^;{]*?\b" + n + r"\([^;{]*?\)\n\{", src, re.M | re.S); a = src[:m.end()].count("\n"); b = a
        while lines[b] != "}": b += 1
        r |= set(range(a, b))
    return r
cand = []
for path, names in FILES.items():
    src = open(f"{TREE}/{path}").read(); lines = src.split("\n")
    where = bodies(src, names) if names else added(path)
    for i in sorted(where):
        l = lines[i]; t = l.strip()
        if not t or t.startswith("//") or t in "{}" or t.startswith(("static ", "_Static", "#", "X(")) and "(" in t and t.endswith((")", "\\")): continue
        code = re.split(r" // ", l)[0]; rest = l[len(code):]
        def add(new, kind):
            if new != code: cand.append((path, i, kind, new + rest))
        for m in re.finditer(r" (<=|>=|==|!=|<|>) ", code):
            o = m.group(1); n = {"<=": "<", ">=": ">", "==": "!=", "!=": "==", "<": "<=", ">": ">="}[o]
            add(code[:m.start(1)] + n + code[m.end(1):], f"{o} to {n}")
        for m in re.finditer(r"&&|\|\|", code):
            add(code[:m.start()] + {"&&": "||", "||": "&&"}[m.group()] + code[m.end():], m.group() + " flipped")
        for m in re.finditer(r" (<<|>>) ", code):
            add(code[:m.start(1)] + {"<<": ">>", ">>": "<<"}[m.group(1)] + code[m.end(1):], m.group(1) + " flipped")
        for m in re.finditer(r" (\||&) ", code):
            add(code[:m.start(1)] + {"|": "&", "&": "|"}[m.group(1)] + code[m.end(1):], m.group(1) + " flipped")
        for m in re.finditer(r" ([+-]) ", code):
            add(code[:m.start(1)] + {"+": "-", "-": "+"}[m.group(1)] + code[m.end(1):], m.group(1) + " flipped")
        for m in re.finditer(r"(?<![\w.])(\d+)u\b", code):
            if "for (" in code and m.start() < code.find(";"): continue
            v = int(m.group(1)); add(code[:m.start()] + f"{v + 1}u" + code[m.end():], f"{v}u to {v + 1}u")
            if v: add(code[:m.start()] + f"{v - 1}u" + code[m.end():], f"{v}u to {v - 1}u")
        if re.match(r"^\s+[\w>\[\]\.\*\(\)\+ ,:-]+ (=|\|=|\+=|-=) .*;$", code) and not re.match(r"^\s+(const |uint|bool|int|Wf|size_t|static|unsigned|__int128|double|float)", code):
            add(re.match(r"^\s*", code).group(0) + ";", "deleted")
        m = re.match(r"^(\s+)(if|else if) \((.*)\)$", code)
        if m:
            add(f"{m.group(1)}{m.group(2)} (1 || ({m.group(3)}))", "always"); add(f"{m.group(1)}{m.group(2)} (0 && ({m.group(3)}))", "never")
random.seed(seed); random.shuffle(cand)
seen = set(); picked = []
for c in cand:
    if (c[0], c[1], c[3]) not in seen: seen.add((c[0], c[1], c[3])); picked.append(c)
out.write(f"# {len(picked)} changes possible, {min(count, len(picked))} tried\n"); out.flush()
if count == 0: sys.exit()
q = queue.Queue(); lock = threading.Lock()
for c in picked[:count]: q.put(c)
def sh(args, w, limit):
    with open(f"{w}/log.txt", "wb") as f:
        try: return subprocess.run(args, cwd=w, stdout=f, stderr=subprocess.STDOUT, timeout=limit).returncode
        except subprocess.TimeoutExpired: return "timeout"
def why(w):
    for l in open(f"{w}/log.txt", errors="replace"):
        if "FAIL" in l or "error:" in l or "FAULT PASSED" in l or "Assertion" in l: return l.strip()[:150]
    return ""
def build(w, source, exe):
    return sh(["clang", "-std=c17", "-O1", *zen5, "-fno-strict-aliasing", "-w", "-Isrc", "-Itools/wavefront", source, "-o", exe, "-lm"], w, 300) == 0
def test(w, path):
    if not path.endswith(("b2_soa.c", "b2_verify.c", "b2_interp.c", "emit.c")):
        if not build(w, "mini.c", "mini"): return "BUILD"
        if sh(["./mini"], w, 60) != 0: return "--ir"
        if "arith_test" in path: return None
    if not build(w, "tools/wavefront/wf_opt_b2_test.c", "b2"): return "BUILD"
    if sh(["./b2", "--self-test"], w, 60) != 0: return "--self-test"
    if sh(["./b2", "--exec", "--inputs", "40"], w, 200) != 0: return "--exec --inputs 40"
    return "--exec" if sh(["./b2", "--exec"], w, 300) != 0 else None
def worker(k):
    w = f"{S}/mut7/a{k}"; shutil.rmtree(w, ignore_errors=True); os.makedirs(w)
    for d in ("src", "tools/wavefront", "tests/wavefront/opt_exec", "tests/wavefront/opt_b2"): shutil.copytree(f"{TREE}/{d}", f"{w}/{d}")
    shutil.copy(f"{S}/mut7/mini/mini.c", f"{w}/mini.c")
    while True:
        try: path, i, kind, new = q.get_nowait()
        except queue.Empty: return
        full = f"{w}/{path}"; text = open(full).read(); lines = text.split("\n"); was = lines[i]; lines[i] = new
        open(full, "w").write("\n".join(lines)); t = time.time()
        try: by = test(w, path)
        except Exception as e: by = "SCRIPT " + repr(e)
        reason = why(w) if by else ""
        open(full, "w").write(text)
        with lock: out.write(f"{'SURVIVES' if by is None else 'caught' if by != 'BUILD' else 'BUILD'}\t{os.path.basename(path)}:{i + 1}\t{kind}\t{by}\t{time.time() - t:.0f} s\t{new.strip()[:200]}\t{reason}\n"); out.flush()
threads = [threading.Thread(target=worker, args=(k,)) for k in range(int(os.environ.get("WORKERS", "4")))]
for t in threads: t.start()
for t in threads: t.join()
out.write("DONE\n"); out.close()
