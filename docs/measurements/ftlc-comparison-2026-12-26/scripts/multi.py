# multi.py: several errors a compile, without the engine's help. Valid programs (c-testsuite) get three mutations each; clang's error
# lines are the reference. "now": what buster-wf-cc says today. "search": the line by bisection over prefixes, then the faulty
# statement is blanked, and the file is compiled again; an error about a name that a blanked text had is not reported.
import os, re, subprocess, random, glob, time, sys
from concurrent.futures import ThreadPoolExecutor
S = "/tmp/claude-0/s/848372609276/scratchpad"; W = "/dev/shm/errmulti"; os.makedirs(W, exist_ok=True)
CC = [S + "/buster-build/buster-wf-cc", "-w", "-c"]; TOK = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|[A-Za-z_]\w*|\.?\d(?:[eEpP][+-]|[\w.])*|->|\+\+|--|<<=|>>=|\.\.\.|[-+*/%&|^=!<>]=|&&|\|\||<<|>>|\S', re.S)
KW = set("auto break case char const continue default do double else enum extern float for goto if inline int long register restrict return short signed sizeof static struct switch typedef union unsigned void volatile while _Bool _Generic main printf".split())
def toks(t): return [m for m in TOK.finditer(t) if not m.group().startswith(("//", "/*"))]
def run(name, text, cnt):
    cnt[0] += 1; p = f"{W}/{name}.c"; open(p, "w").write(text)
    r = subprocess.run(CC + [p, "-o", f"{W}/{name}.o"], capture_output=True, timeout=30)
    return None if r.returncode == 0 else r.stderr.decode(errors="replace").strip().split("\n")[0].split("): ", 1)[-1]
strip = lambda m: re.sub(r"^line \d+: ", "", m) if m else m
def scan(text):
    # For each line end: what closes the text up to it: a `;` where a statement is open, brackets, and #endif.
    ts = toks(text); ends = [m.end() for m in re.finditer("\n", text)]; out = []; stack = []; ifs = 0; k = 0; last = ";"; pp = -1
    dirs = {m.start(1): (m.end(), m.group(2)) for m in re.finditer(r"^[ \t]*(#)[ \t]*(\w*)[^\n]*(?:\\\n[^\n]*)*", text, re.M)}
    for e in ends:
        while k < len(ts) and ts[k].start() < e:
            m = ts[k]; k += 1; c = m.group()
            if m.start() in dirs: pp, d = dirs[m.start()]; ifs += d in ("if", "ifdef", "ifndef"); ifs -= d == "endif"; continue
            if m.start() < pp: continue
            if c in "([{": stack.append(c)
            elif c in ")]}" and stack: stack.pop()
            last = c
        inner = "".join({"(": ")", "[": "]"}[x] for x in reversed(stack) if x != "{"); braces = "}" * stack.count("{")
        out.append(inner + (";" if inner or braces or last not in ";}" else "") + braces + "\n" + "#endif\n" * ifs)
    return ends, out
def t_line(text, t): return text.count('\n', 0, t.end()) + 1
def search(name, text):
    cnt = [0]; out = []; gone = set(); seen = set()
    for _ in range(40):
        msg = run(name, text, cnt)
        if msg is None: break
        want = strip(msg); ends, close = scan(text); lo, hi = 0, len(ends)
        while hi - lo > 1:
            mid = (lo + hi) // 2
            if strip(run(name, text[:ends[mid - 1]] + close[mid - 1], cnt)) == want: hi = mid
            else: lo = mid
        named = re.search(r"'([A-Za-z_]\w*)'", want); quiet = named and named.group(1) in gone and re.search(r"undeclared|unknown type|no member|label", want)
        at = hi
        if want.startswith(("expected ';' after", "unexpected ", "a '(' is never closed")):   # clang names the end of the token before
            m = re.match(r"unexpected '(.*)' after '(.*)'", want); before = [k for k, t in enumerate(toks(text)) if t.start() < ends[hi - 1]]; tt = toks(text)
            first = next((k for k in before if t_line(text, tt[k]) == hi and (not m or (tt[k].group() == m.group(1) and k and tt[k - 1].group() == m.group(2)))), None)
            if first: at = t_line(text, tt[first - 1])
        if not quiet: out.append((at, want))
        a, b = (ends[hi - 2] if hi > 1 else 0), ends[hi - 1]; ts = toks(text); inline = [k for k, m in enumerate(ts) if a <= m.start() < b]
        if not inline: break
        i = inline[0]
        while i > 0 and ts[i - 1].group() not in ";{}" and not text[text.rfind("\n", 0, ts[i - 1].start()) + 1:].lstrip().startswith("#"): i -= 1
        j = inline[-1]; depth = 0
        for k in range(i, len(ts)):
            c = ts[k].group(); depth += c in "(["; depth -= c in ")]"
            if k >= inline[-1] and (c in "{}" or (c == ";" and depth <= 0)): j = k; break
        # Of several statements on the line, or a `for`, all of it goes; braces stay, so that the function's shape does.
        s0, e0 = ts[i].start(), ts[j].start() if ts[j].group() in "{}" else ts[j].end()
        cut = text[s0:e0]; gone |= {m.group() for m in toks(cut) if re.match(r"[A-Za-z_]", m.group())} - KW
        inside = text[:s0].count("{") > text[:s0].count("}"); braces = "".join(m.group() for m in toks(cut) if m.group() in ("{", "}"))
        lead = ("if(1)" if inside and ts[j].group() == "{" and not braces else ""); fill = lead + braces + ("" if ts[j].group() in "{}" else ";")
        blank = re.sub(r"[^\n]", " ", cut); new = text[:s0] + fill + blank + text[e0:]
        if new == text or (hi, want) in seen: break
        seen.add((hi, want)); text = new
    return out, cnt[0]
def mutate(name, text):
    r = random.Random(name); ts = toks(text); body = []; depth = 0; pp = [(m.start(), m.end()) for m in re.finditer(r"^[ \t]*#[^\n]*(?:\\\n[^\n]*)*", text, re.M)]
    for k, m in enumerate(ts):
        c = m.group()
        if any(s <= m.start() < e for s, e in pp): continue
        depth += c == "{"; depth -= c == "}"
        if depth > 0: body.append(k)
    edits = {}; used = set(); tries = 0
    while len(edits) < 3 and tries < 200 and body:
        tries += 1; k = r.choice(body); m = ts[k]; c = m.group(); ln = text.count("\n", 0, m.start())
        if ln in used: continue
        nxt = ts[k + 1].group() if k + 1 < len(ts) else ""; prv = ts[k - 1].group()
        if c == ";" and r.random() < 0.3: edits[k] = " "
        elif c == ")" and r.random() < 0.15: edits[k] = " "
        elif prv in (".", "->") and re.match(r"[A-Za-z_]", c): edits[k] = "zz_member"
        elif re.match(r"[A-Za-z_]", c) and c not in KW and nxt != ":" and prv not in ("struct", "union", "enum", "goto", "int", "char", "*") and r.random() < 0.5: edits[k] = f"zz_{len(edits)}"
        elif c == "(" and re.match(r"[A-Za-z_]", prv) and prv not in KW and r.random() < 0.5: edits[k] = "(1, 2, 3, 4, 5, 6, 7, 8, 9" + ("" if nxt == ")" else ", ")
        else: continue
        used.add(ln)
    out = []; at = 0
    for k in sorted(edits): out += [text[at:ts[k].start()], edits[k]]; at = ts[k].end()
    return "".join(out) + text[at:]
def one(path):
    name = os.path.basename(path)[:-2]; text = mutate(name, open(path).read()); p = f"{W}/{name}.m.c"; open(p, "w").write(text)
    pick = lambda e: sorted({int(x) for x in re.findall(r"\.m\.c:(\d+):\d+: (?:fatal )?error", e.decode(errors="replace"))})
    ref = pick(subprocess.run(["clang", "-std=gnu17", "-w", "-ferror-limit=0", "-fsyntax-only", p], capture_output=True).stderr)
    if not ref: return None
    ft = pick(subprocess.run([S + "/bin/ftlc", "-std=gnu17", "-w", "-fsyntax-only", p], capture_output=True).stderr)
    msg = run(name, text, [0]); m = re.match(r"line (\d+):", msg or ""); now = [int(m.group(1))] if m else []
    found, n = search(name, text)
    return name, ref, ft, now, sorted({l for l, _ in found}), msg, found, n
if __name__ == "__main__":
    files = sorted(glob.glob(sys.argv[1] + "/*.c")); t = time.time()
    with ThreadPoolExecutor(4) as ex: res = [r for r in ex.map(one, files) if r]
    tot = sum(len(r[1]) for r in res); print(f"{len(res)} mutated programs that clang refuses, {tot} error lines by clang; {sum(r[7] for r in res)} compiles for the search, {time.time() - t:.1f} s")
    for nm, i in (("ftlc", 2), ("buster now", 3), ("buster + search", 4)):
        hit = sum(len(set(r[1]) & set(r[i])) for r in res); said = sum(len(r[i]) for r in res); first = sum(1 for r in res if r[i] and r[i][0] == r[1][0])
        near = sum(sum(1 for l in r[1] if any(abs(l - x) <= 1 for x in r[i])) for r in res)
        print(f"{nm:16} says {said:4d} lines, {hit:4d} of clang's ({100 * hit / tot:.0f}%; {100 * near / tot:.0f}% within a line), first error on clang's first line in {first} of {len(res)}, refuses {sum(1 for r in res if r[i])}")
    print("accepted by buster:", sum(1 for r in res if r[5] is None))
    if len(sys.argv) > 2:
        for r in res[:int(sys.argv[2])]: print(r[0], "clang", r[1], "ftlc", r[2], "search", r[6])
