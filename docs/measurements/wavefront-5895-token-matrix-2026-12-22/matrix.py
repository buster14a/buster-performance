import os, struct, subprocess, sys, itertools, collections, time
from concurrent.futures import ThreadPoolExecutor
S = os.path.dirname(os.path.abspath(__file__)); W = S + '/m'
CHARS = [r"''", r"L''", r"u''", r"U''", r"u8''", r"u8'a'", r"u'ab'", r"U'ab'", r"L'ab'", r"'\x'", r"'\xfff'", r"L'\xfffffffff'",
  r"'\400'", r"'\u12'", r"'\ud800'", r"'\u0041'", r"'\U00110000'", r"'\q'", "'\u00e9'", "u'\U0001F600'", "'ab'", "'abcde'", r"'\''", r"'\"'", r"L'\n'", r"'\377'"]
NUMS = ["0x", "08", "0b", "0b2", "0b101", "1e", "1e+", "0x1.0", "0x1p", "1.2.3", "1__2", "12abc", "0xg", "1ull2", "99999999999999999999999",
  "0xffffffffffffffffff", ".5.5", "1..2", "0x1e+1", "1uu", "1lul", "1.f.f", "1e99999", "0x1p99999", "1.0qq", "1.0L", "0x1p+3f", "5e-3", "1'000"]
STRS = [r'"\x"', r'"\xfff"', r'"\400"', r'"\u12"', r'"\ud800"', r'"\u0041"', r'"\U00110000"', r'"\q"', r'u"\x"', r'L"\x"', r'u8"\xfff"', r'U"\ud800"', '"\u00e9"', r'"\\"', r'L"a" u"b"', r'"a\"b"']
MISC = ["@", "`", "$", "\\", "\u00e9", "\x01", "#", "##", "%:", "...", "a@b", "\\u12", "\\u00e9", "\\ud800x", "+ +", "a . b"]
KINDS = [("char", CHARS), ("num", NUMS), ("str", STRS), ("misc", MISC)]
# phase 4 only: the token is never converted, so its validity as a constant can't matter
DEAD = {
 "stringize":        "#define T(x) #x\nconst char s[] = T(%s);\n",
 "stringize_nested": "#define T(x) #x\n#define X(x) T(x)\nconst char s[] = X(%s);\n",
 "stringize_va":     "#define T(...) #__VA_ARGS__\nconst char s[] = T(%s, z);\n",
 "stringize_body":   "#define T(x) #x\n#define X(x) T(x)\n#define B %s\nconst char s[] = X(B);\n",
 "drop_arg":         "#define D(x) 1\nint s = D(%s);\n",
 "drop_nested":      "#define D(x) 1\n#define I(x) x\nint s = D(I(%s));\n",
 "drop_in_body":     "#define D(x) 1\nint f(void) { return D(%s); }\nint s = 1;\n",
 "unused_obj":       "#define U %s\nint s = 1;\n",
 "unused_fn":        "#define U(x) x %s\nint s = 1;\n",
 "body_dropped":     "#define D(x) 1\n#define B %s\nint s = D(B);\n",
 "skipped":          "#if 0\n%s\n#endif\nint s = 1;\n",
 "skipped_define":   "#if 0\n#define Q %s\n#endif\nint s = 1;\n",
 "elif_after_taken": "#if 1\nint s = 1;\n#elif %s\n#endif\n",
 "unknown_pragma":   "#pragma foo %s\nint s = 1;\n",
}
LIVE = {"live": "int s = %s;\n", "live_arg": "#define I(x) x\nint s = I(%s);\n", "live_body": "#define B %s\nint s = B;\n"}
CC = {"wf": [S + "/buster-wf-cc", "-std=c17", "-c"], "clang": ["clang", "-w", "-std=c17", "-c"], "gcc": ["gcc", "-w", "-std=c17", "-c"]}
def sym(path):
    d = open(path, 'rb').read(); off = struct.unpack_from('<Q', d, 40)[0]; n = struct.unpack_from('<H', d, 60)[0]
    sh = [struct.unpack_from('<IIQQQQIIQQ', d, off + 64 * i) for i in range(n)]
    for h in sh:
        if h[1] == 2:
            st = sh[h[6]]
            for o in range(h[4], h[4] + h[5], 24):
                nm, info, oth, shn, val, sz = struct.unpack_from('<IBBHQQ', d, o)
                e = d.index(b'\0', st[4] + nm)
                if d[st[4] + nm:e] == b's' and 0 < shn < 0xff00:
                    t = sh[shn]; return bytes(sz) if t[1] == 8 else d[t[4] + val:t[4] + val + sz]
    return b'<no s>'
def run(j):
    i, c, who = j; src = f"{W}/{i}.c"; o = f"{W}/{i}.{who}.o"
    r = subprocess.run(CC[who] + [src, "-o", o], capture_output=True, timeout=20)
    if r.returncode: return ("crash" if r.returncode < 0 or r.returncode > 2 else "refuse", r.stderr.decode('utf8', 'replace').strip().split('\n')[0])
    return ("ok", sym(o))
def main():
    t0 = time.time(); cases = []
    for ctxs, live in ((DEAD, False), (LIVE, True)):
        for ctx, tpl in ctxs.items():
            for kind, toks in KINDS:
                for tok in toks:
                    i = len(cases); open(f"{W}/{i}.c", "w").write(tpl.replace("%s", tok, 1)); cases.append((i, ctx, kind, tok, live))
    jobs = [(c[0], c, w) for c in cases for w in CC]
    with ThreadPoolExecutor(4) as ex: res = dict(zip([(j[0], j[2]) for j in jobs], ex.map(run, jobs)))
    done = collections.Counter(); agree = 0; bad = []; split = 0
    for i, ctx, kind, tok, live in cases:
        w, c, g = (res[i, x] for x in ("wf", "clang", "gcc"))
        for n, r in (("wf", w), ("clang", c), ("gcc", g)): done[n, r[0]] += 1
        if c[0] != g[0] or (c[0] == "ok" and c[1] != g[1]): split += 1; continue
        agree += 1
        if w[0] != c[0] or (w[0] == "ok" and w[1] != c[1]): bad.append((live, ctx, kind, tok, w, c))
    print(f"{len(cases)} cases, {agree} with clang==gcc, {split} oracle splits, {len(bad)} differ, {time.time()-t0:.0f}s"); print(dict(done))
    for live in (False, True):
        b = [x for x in bad if x[0] == live]; print(f"\n== {'LIVE' if live else 'DEAD'}: {len(b)}")
        g = collections.defaultdict(list)
        for _, ctx, kind, tok, w, c in b:
            why = w[0] + ": " + w[1].split("): ")[-1] if w[0] != "ok" else ("accepted" if c[0] != "ok" else f"wrong bytes")
            g[why, kind].append((ctx, tok, w[1] if w[0] == 'ok' else '', c[1] if c[0] == 'ok' else ''))
        for (why, kind), v in sorted(g.items(), key=lambda t: -len(t[1])):
            print(f"[{len(v):3}] {kind:4} {why}"); by = collections.defaultdict(list)
            for ctx, tok, a, c in v: by[tok].append(ctx)
            for tok, cs in by.items(): print("        ", repr(tok), ", ".join(cs))
            if why == "wrong bytes": print("         e.g. wf", v[0][2], "clang", v[0][3])
main()
