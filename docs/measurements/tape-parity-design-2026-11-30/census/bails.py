#!/usr/bin/env python3
# The tape path's distinct refusal reasons (the strings its sources pass to a bail), sorted into three kinds by the
# patterns below: a limit of the path's own tables, a program clang rejects too (to be reported), and everything else
# (a construct or an option the path doesn't compile yet). The patterns are a first sorting, not a review of each line.
import re, sys
limit = re.compile(r"\bfull\b|too deep|too many|too large|too long|too far|don't fit|doesn't fit|is spent|^\"more |more .* than|room|levels deep|hold\b|nested too")
error = re.compile(r"^\"expected|isn't declared|defined twice|unterminated|without its|without an? |outside a|wrong number|ends inside|that fails|redefined|undefined|that isn't|isn't a |aren't |doesn't have|declared as|no association|after its conditional|a } where|used but never|#error|of something that isn't|that names no|out of its array|out of range|more initializers|longer than the array|apart|no token|no string|makes no")
rows = [l.strip() for l in open(sys.argv[1]) if l.strip()]
kinds = {'limit': [], 'error': [], 'construct': []}
for row in rows:
    reason = row.split(' ', 1)[1]
    if limit.search(reason): kinds['limit'].append(reason)
    elif error.search(reason): kinds['error'].append(reason)
    else: kinds['construct'].append(reason)
print('distinct reasons', len(rows))
for k in ('limit', 'error', 'construct'):
    print(k, len(kinds[k]))
if len(sys.argv) > 2:
    for r in kinds[sys.argv[2]]: print('   ', r)
