import sys, re, os
# Adjacent C string literals in the given files, joined; those holding "fallthrough" and a function body are written as programs.
out = sys.argv[1]
os.makedirs(out, exist_ok=True)
n = 0
seen = set()
def decode(body):
    res = []
    i = 0
    while i < len(body):
        c = body[i]
        if c == '\\':
            d = body[i+1]
            if d == 'n': res.append('\n'); i += 2
            elif d == 't': res.append('\t'); i += 2
            elif d == 'r': res.append('\r'); i += 2
            elif d in '"\'\\?': res.append(d); i += 2
            elif d == 'x':
                j = i + 2
                while j < len(body) and body[j] in '0123456789abcdefABCDEF': j += 1
                res.append(chr(int(body[i+2:j], 16) & 0xff)); i = j
            elif d in '01234567':
                j = i + 1
                while j < len(body) and j < i + 4 and body[j] in '01234567': j += 1
                res.append(chr(int(body[i+1:j], 8) & 0xff)); i = j
            else: res.append(d); i += 2
        else:
            res.append(c); i += 1
    return ''.join(res)
for path in sys.argv[2:]:
    text = open(path, encoding='latin-1').read()
    i = 0; L = len(text)
    groups = []
    cur = None
    while i < L:
        c = text[i]
        if text.startswith('//', i):
            j = text.find('\n', i); i = L if j < 0 else j
            continue
        if text.startswith('/*', i):
            j = text.find('*/', i + 2); i = L if j < 0 else j + 2
            continue
        if c == '"':
            j = i + 1
            while text[j] != '"':
                j += 2 if text[j] == '\\' else 1
            s = decode(text[i+1:j])
            if cur is None: cur = []
            cur.append(s)
            i = j + 1
            continue
        if c == "'":
            j = i + 1
            while text[j] != "'":
                j += 2 if text[j] == '\\' else 1
            i = j + 1
            if cur is not None: groups.append(''.join(cur)); cur = None
            continue
        if c in ' \t\r\n':
            i += 1; continue
        if cur is not None: groups.append(''.join(cur)); cur = None
        i += 1
    if cur is not None: groups.append(''.join(cur))
    for g in groups:
        if 'fallthrough' in g and '{' in g and g not in seen:
            seen.add(g)
            with open(os.path.join(out, 'x%05d.c' % n), 'w', encoding='latin-1') as f: f.write(g)
            n += 1
print(n)
