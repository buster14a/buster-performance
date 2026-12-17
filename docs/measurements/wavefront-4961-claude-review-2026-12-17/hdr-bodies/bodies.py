import re, sys
# For the static inline function bodies in the headers `clang -H` lists, count those whose raw text holds a '#'
# or names a macro (any name #defined anywhere in the `clang -E -dD` output, predefined ones included).
hdr_list, dd = sys.argv[1], sys.argv[2]
macros = set()
fnlike = set()
for line in open(dd, errors="replace"):
    m = re.match(r"#define\s+([A-Za-z_]\w*)(\()?", line)
    if m:
        macros.add(m.group(1))
        if m.group(2):
            fnlike.add(m.group(1))
paths = []
for line in open(hdr_list, errors="replace"):
    m = re.match(r"^\.+ (\S+)$", line.rstrip())
    if m and m.group(1) not in paths:
        paths.append(m.group(1))
def strip(text):
    # remove comments, keep newlines and string/char literals' extent
    out = []
    i, n = 0, len(text)
    while i < n:
        c = text[i]
        if text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            out.append(" " * (j - i))
            i = j
        elif text.startswith("//", i):
            j = text.find("\n", i)
            j = n if j < 0 else j
            out.append(" " * (j - i))
            i = j
        elif c == '"' or c == "'":
            j = i + 1
            while j < n and text[j] != c:
                j += 2 if text[j] == "\\" else 1
            out.append(text[i:j + 1])
            i = j + 1
        else:
            out.append(c)
            i += 1
    return "".join(out)
ident = re.compile(r"[A-Za-z_]\w*")
tot = dict(bodies=0, bytes=0, clean=0, clean_bytes=0, hash=0, macro=0, macro_bytes=0)
names = {}
for p in paths:
    t = strip(open(p, errors="replace").read())
    depth = 0
    i = 0
    n = len(t)
    decl_start = 0
    while i < n:
        c = t[i]
        if c == "#" and depth == 0:
            # skip a directive line (with splices)
            j = i
            while j < n and t[j] != "\n":
                j += 2 if t[j] == "\\" else 1
            i = j + 1
            decl_start = i
            continue
        if c == "{" and depth == 0:
            decl = t[decl_start:i]
            body_start = i
            d = 0
            j = i
            while j < n:
                if t[j] == "{":
                    d += 1
                elif t[j] == "}":
                    d -= 1
                    if d == 0:
                        break
                j += 1
            body = t[body_start:j + 1]
            if re.search(r"\bstatic\b", decl) and re.search(r"\)\s*$", decl.strip() + "") or (re.search(r"\bstatic\b", decl) and ")" in decl and "=" not in decl.split(")")[-1]):
                tot["bodies"] += 1
                tot["bytes"] += len(body)
                has_hash = "#" in body
                hits = [m.group(0) for m in ident.finditer(body) if m.group(0) in macros and (m.group(0) not in fnlike or re.match(r"\s*\(", body[m.end():]))]
                if has_hash:
                    tot["hash"] += 1
                if hits:
                    tot["macro"] += 1
                    tot["macro_bytes"] += len(body)
                    for w in set(hits):
                        names[w] = names.get(w, 0) + 1
                if not has_hash and not hits:
                    tot["clean"] += 1
                    tot["clean_bytes"] += len(body)
            i = j + 1
            decl_start = i
            continue
        if c in ";}" and depth == 0:
            decl_start = i + 1
        i += 1
print("headers %d, macro names %d (function-like %d; a function-like name counts only when '(' follows it)" % (len(paths), len(macros), len(fnlike)))
print("static function bodies %d (%d bytes): no '#' and no macro name %d (%d bytes, %.1f%% of bodies, %.1f%% of bytes); with '#' %d; naming a macro %d (%d bytes)" % (
    tot["bodies"], tot["bytes"], tot["clean"], tot["clean_bytes"], 100.0 * tot["clean"] / tot["bodies"], 100.0 * tot["clean_bytes"] / tot["bytes"], tot["hash"], tot["macro"], tot["macro_bytes"]))
print("macro names most often met in bodies:", sorted(names.items(), key=lambda kv: -kv[1])[:15])
