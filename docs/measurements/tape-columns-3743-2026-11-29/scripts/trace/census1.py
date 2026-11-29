# census1.py DIR: the capture's intervals by kind, and the statement bodies' novelty at each key level.
import collections, sys
import steps
S = steps.load(sys.argv[1])
I = steps.intervals(S)
tok = collections.Counter(); code = collections.Counter(); cnt = collections.Counter()
for kind, p0, p1, c0, c1, snap, mi in I:
    tok[kind] += p1 - p0; code[kind] += c1 - c0; cnt[kind] += 1
T = sum(tok.values()); C = sum(code.values())
print('intervals: %d; tokens %d; code bytes %d' % (len(I), T, C))
for k in steps.TAGS[:5]:
    print('  %-5s %6d intervals, %6d tokens (%4.1f%%), %6d code bytes (%4.1f%%)' % (k, cnt[k], tok[k], 100.0 * tok[k] / T, code[k], 100.0 * code[k] / C))
bodies = [x for x in I if x[0] == 'body']
BT = tok['body']
for level in (0, 1, 2):
    seen = collections.Counter(); first_tokens = 0; first_code = 0; once_tokens = 0
    keys = []
    for kind, p0, p1, c0, c1, snap, mi in bodies:
        k = steps.key(S, p0, p1, level); keys.append(k)
        if k not in seen: first_tokens += p1 - p0; first_code += c1 - c0
        seen[k] += 1
    for (kind, p0, p1, c0, c1, snap, mi), k in zip(bodies, keys):
        if seen[k] == 1: once_tokens += p1 - p0
    print('level %d: %d bodies, %d distinct keys; first instances hold %d tokens (%.1f%% of the bodies\' %d) and %.1f%% of their code; keys seen once %.1f%% of tokens; repeats %.1f%%'
          % (level, len(bodies), len(seen), first_tokens, 100.0 * first_tokens / BT, BT, 100.0 * first_code / code['body'], 100.0 * once_tokens / BT, 100.0 * (BT - first_tokens) / BT))
    if level == 1: keys1 = keys
# The template proxy at level 1: instances of one key with the same code length, and with the same bytes.
groups = collections.defaultdict(list)
for x, k in zip(bodies, keys1): groups[k].append(x)
same_len = 0; diff_len = 0; same_bytes = 0; total_rep = 0; tokens_ok = 0; tokens_bad = 0
bad = []
for k, g in groups.items():
    if len(g) < 2: continue
    l0 = g[0][4] - g[0][3]; b0 = steps.code(S, g[0])
    ok = True
    for x in g[1:]:
        total_rep += 1
        l = x[4] - x[3]
        if l == l0:
            same_len += 1
            if steps.code(S, x) == b0: same_bytes += 1
        else: diff_len += 1; ok = False
    t = sum(x[2] - x[1] for x in g[1:])
    if ok: tokens_ok += t
    else: tokens_bad += t; bad.append((t, len(g), steps.shape(S, g[0][1], g[0][2])))
print('level 1 repeats: %d; same code length as their key\'s first %d (%.1f%%), same bytes %d (%.1f%%); tokens in keys whose instances all have one length %d, in keys that do not %d'
      % (total_rep, same_len, 100.0 * same_len / total_rep, same_bytes, 100.0 * same_bytes / total_rep, tokens_ok, tokens_bad))
bad.sort(reverse=True)
for t, n, s in bad[:12]: print('   differing lengths: %5d tokens, %4d instances: %s' % (t, n, s[:100]))
