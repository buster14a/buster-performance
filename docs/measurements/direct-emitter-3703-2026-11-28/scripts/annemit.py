import sys, re, collections
# The share of an annotation's cycles on the emitter's own lines (the byte or word stores, the cursor tests, the
# ModRM/REX arithmetic), by the source line printed before each instruction. -v prints the lines.
old = [r'obj->text', r'\*p\+\+', r'memcpy\(p', r'x86_', r'put_mem_disp', r'disp >= -128', r'disp == 0 && b', r'b == 4u',
       r'obj->overflow', r'r << 3', r'\(dst & 7u\)', r'\(src & 7u\)', r'size >= 4u', r'size == 2u \?', r'0xc0u', r'p - obj',
       r'fixup', r'rela', r'labels\[']
new = [r'x86w_', r'fast_text', r'prefixed', r'rex_', r'head_mem', r'\*length = ', r'next = ', r'uint8_t\* next',
       r'const uint32_t (r|b|sib|none|short_disp|mod|disp_bytes|present|narrow|extend|operand16|wide|rex|one|short_imm) = ',
       r'const uint64_t (disp_bits|body|opcode|modrm|word|head|mem|value) = ', r'return \(uint64_t\)\(\(mod',
       r'return \(body', r'return 0x40u', r'return 0xc0u', r'return \(uint32_t\)\(rex', r'return p \+', r'return x86w_']
pat = re.compile('|'.join(old + new))
verbose = '-v' in sys.argv
for path in [a for a in sys.argv[1:] if a != '-v']:
    acc = collections.Counter(); cur = '?'; total = 0.0; emit = 0.0; samples = ''
    for line in open(path, errors='replace'):
        m = re.match(r'\s*Percent.*\((\d+) samples', line)
        if m: samples = m.group(1)
        m = re.match(r'\s+:\s+\d+\s+(.*\S)', line)
        if m and not re.match(r'\s+:\s+[0-9a-f]+:', line):
            cur = m.group(1); continue
        m = re.match(r'\s+(\d+\.\d+)\s+:\s+[0-9a-f]+:', line)
        if m:
            p = float(m.group(1)); total += p
            if pat.search(cur): emit += p; acc[cur[:100]] += p
    print('%-40s %6s samples  emit %5.1f%% of %5.1f' % (path.split('/')[-1], samples, emit, total))
    if verbose:
        for k, v in acc.most_common(20): print('   %6.2f  %s' % (v, k))
