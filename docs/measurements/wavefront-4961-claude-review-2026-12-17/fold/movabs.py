# Count movabs immediates in an object's disassembly (objdump -d --no-show-raw-insn on stdin) by the width they need.
import sys, re
tot = s32 = u32 = big = 0
vals = {}
for line in sys.stdin:
    m = re.search(r'\tmovabs \$(0x[0-9a-f]+),%(\w+)', line)
    if not m:
        continue
    v = int(m.group(1), 16)
    tot += 1
    sv = v - (1 << 64) if v >= 1 << 63 else v
    if -2**31 <= sv < 2**31:
        s32 += 1
    elif 0 <= v < 2**32:
        u32 += 1
    else:
        big += 1
    vals[sv] = vals.get(sv, 0) + 1
print('movabs', tot, 'fit_signed32', s32, 'fit_only_unsigned32', u32, 'need64', big)
print('bytes_saved_if_narrowed', s32 * 3 + u32 * 5)
print('top', sorted(vals.items(), key=lambda x: -x[1])[:12])
