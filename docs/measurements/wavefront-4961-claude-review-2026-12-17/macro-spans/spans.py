import re, sys
# Token spans between macro-state changes (#define/#undef) in `clang -E -dD` output.
tok = re.compile(r'''[A-Za-z_]\w*|\.?\d(?:[eEpP][+-]|[\w.])*|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|->|\+\+|--|<<=|>>=|<<|>>|<=|>=|==|!=|&&|\|\||[-+*/%&|^]=|\.\.\.|##|\S''')
spans = []
cur = 0
for line in open(sys.argv[1], errors="replace"):
    s = line.lstrip()
    if s.startswith("#"):
        if re.match(r"#\s*(define|undef)\b", s):
            spans.append(cur)
            cur = 0
        continue
    cur += len(tok.findall(line))
spans.append(cur)
total = sum(spans)
spans_sorted = sorted(spans, reverse=True)
print("state changes %d, tokens %d, spans with tokens %d" % (len(spans) - 1, total, sum(1 for x in spans if x)))
print("longest spans:", spans_sorted[:10])
for t in (256, 1024, 4096, 8192, 16384, 49152):
    inside = sum(x for x in spans if x >= t)
    print("tokens in spans of at least %6d tokens: %8d (%.1f%%), %d spans" % (t, inside, 100.0 * inside / total, sum(1 for x in spans if x >= t)))
