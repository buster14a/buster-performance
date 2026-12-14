# Static count of #define lines' shapes in the system headers a unit includes (deps list relative to raddebugger/build).
import re, sys, os
kit = sys.argv[1]; deps = sys.argv[2]
base = os.path.join(kit, 'raddebugger', 'build')
lazy_ok = set(b'abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_ \t()[]{},;+-*<>=!&|^~.:?')
counts = {}
def add(k): counts[k] = counts.get(k, 0) + 1
for rel in open(deps).read().split():
    path = os.path.normpath(os.path.join(base, rel))
    system = '/headers/' in path
    if not system or not os.path.exists(path):
        continue
    data = open(path, 'rb').read()
    # join spliced lines
    data = data.replace(b'\\\n', b'')
    for line in data.split(b'\n'):
        m = re.match(rb'\s*#\s*define\s+([A-Za-z_][A-Za-z_0-9]*)(.*)$', line)
        if not m:
            continue
        name, rest = m.group(1), m.group(2)
        if rest.startswith(b'('):
            add('function-like'); continue
        body = rest
        comment = None
        i = body.find(b'/')
        if i >= 0:
            comment = body[i:]
            body = body[:i]
        clean = all(c in lazy_ok for c in body) and b'__VA_' not in body
        toks = body.split()
        one = len(toks) <= 1 and (not toks or re.fullmatch(rb'[A-Za-z_0-9]+', toks[0]) is not None)
        if comment is None:
            add('object, clean' if clean else 'object, other bytes')
        else:
            closed = (comment.startswith(b'/*') and comment.find(b'*/') > 0 and comment[comment.find(b'*/')+2:].strip() == b'') or comment.startswith(b'//')
            add(('object, clean + one comment' if closed else 'object, comment not closed or more') if clean else 'object, other bytes + comment')
        add('object, one token or none' if one else 'object, several tokens')
for k, v in sorted(counts.items()):
    print('%6d  %s' % (v, k))
