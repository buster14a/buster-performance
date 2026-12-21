#!/usr/bin/env python3
# analyze.py DATA_DIR CORPUS REPS PERIOD TOKENS OUT_DIR
# Joins IBS op samples (rip, op_data, op_data3, linear data address) with the engine address map and the binary's
# line tables: per stage and per data region, loads, stores, L1D misses, L2 misses and miss latency, scaled to one
# compile. Disposable census tooling.
import bisect, collections, os, subprocess, sys
data_dir, corpus, reps, period, tokens, out_dir = sys.argv[1], sys.argv[2], int(sys.argv[3]), int(sys.argv[4]), int(sys.argv[5]), sys.argv[6]
os.makedirs(out_dir, exist_ok=True)
binary = os.path.join(data_dir, 'buster-wf-cc-map')
scale = period / reps  # uops a compile per sample

# ---- address map
eng = None; tile = None; efields = []; tfields = []; pointees = {}; stack_probe = None; slabs = []
seen = set()
for line in open(os.path.join(data_dir, 'raw', 'maps', corpus + '.capmap')):
    if line in seen:
        continue
    seen.add(line)
    name, a, sz, p = line.split()
    a = int(a, 16); sz = int(sz, 16); p = int(p, 16)
    if name == 'E.engine': eng = (a, a + sz); continue
    if name == 'T.tile': tile = (a, a + sz); continue
    if name == 'X.stack_probe': stack_probe = a; continue
    if name.startswith('X.'): slabs.append((a, a + sz, name[2:])); continue
    if name.startswith('E.'): efields.append((a, name[2:], sz))
    else: tfields.append((a, name[2:], sz))
    if p != 0 and p not in pointees:
        pointees[p] = name
efields.sort(); tfields.sort()
pbase = sorted(pointees)
sections = []
for line in open(os.path.join(data_dir, 'raw', 'sections.txt')):
    parts = line.replace('[', ' ').replace(']', ' ').split()
    if len(parts) >= 6 and parts[1].startswith('.') and parts[2] in ('PROGBITS', 'NOBITS', 'INIT_ARRAY', 'FINI_ARRAY'):
        addr = int(parts[3], 16); size = int(parts[5], 16)
        if addr != 0:
            sections.append((addr, addr + size, parts[1]))
syms = []
for line in open(os.path.join(data_dir, 'raw', 'nm.txt')):
    parts = line.split()
    if len(parts) == 4 and parts[2] in 'rRdDbB':
        syms.append((int(parts[0], 16), int(parts[1], 16), parts[3]))
syms.sort()
sym_addr = [s[0] for s in syms]

def field(fields, addr):
    i = bisect.bisect_right([f[0] for f in fields], addr) - 1
    return fields[i][1] if i >= 0 else '?'
ef_addr = [f[0] for f in efields]; tf_addr = [f[0] for f in tfields]
def classify(addr):
    if addr >= 0xffff800000000000:
        return 'kernel'
    if eng[0] <= addr < eng[1]:
        return 'E:' + efields[bisect.bisect_right(ef_addr, addr) - 1][1]
    if tile is not None and tile[0] <= addr < tile[1]:
        return 'T:' + tfields[bisect.bisect_right(tf_addr, addr) - 1][1]
    if stack_probe - (1 << 20) <= addr < 0x800000000000 and addr > stack_probe - (8 << 20) and addr >= 0x7ffffff00000:
        return 'stack'
    for lo, hi, nm in sections:
        if lo <= addr < hi:
            i = bisect.bisect_right(sym_addr, addr) - 1
            if i >= 0 and syms[i][0] <= addr < syms[i][0] + max(syms[i][1], 1):
                return 'bin' + nm + ':' + syms[i][2]
            return 'bin' + nm
    i = bisect.bisect_right(pbase, addr) - 1
    if i >= 0 and addr - pbase[i] < (1 << 30):
        return 'P:' + pointees[pbase[i]][2:]
    return 'other'

# ---- samples
samples = []
rips = set()
proc = subprocess.Popen(['zstd', '-dc', os.path.join(data_dir, 'raw_data', corpus + '.samples.tsv.zst')], stdout=subprocess.PIPE, text=True)
for line in proc.stdout:
    r, d, d3, la = line.split()
    r = int(r, 16); d = int(d, 16); d3 = int(d3, 16); la = int(la, 16)
    samples.append((r, d, d3, la))
    if r < 0x800000000000:
        rips.add(r)
proc.wait()

# ---- symbolize unique user rips (outermost function = stage owner, innermost file:line = site)
rip_list = sorted(rips)
sym_in = '\n'.join('0x%x' % r for r in rip_list) + '\n'
res = subprocess.run(['llvm-symbolizer', '--inlining', '-e', binary], input=sym_in, capture_output=True, text=True).stdout
blocks = res.split('\n\n')
rip_info = {}
for r, blk in zip(rip_list, blocks):
    lines = [l for l in blk.split('\n') if l]
    if len(lines) >= 2:
        inner_fn = lines[0]; inner_loc = lines[1]
        outer_fn = lines[-2]; outer_loc = lines[-1]
    else:
        inner_fn = outer_fn = '?'; inner_loc = outer_loc = '?:0:0'
    def loc(l):
        p = l.rsplit(':', 2)
        return os.path.basename(p[0]), (int(p[1]) if len(p) > 1 and p[1].isdigit() else 0)
    f_in, l_in = loc(inner_loc); f_out, l_out = loc(outer_loc)
    rip_info[r] = (outer_fn, f_out, inner_fn, f_in, l_in, l_out)

def stage_of(outer_fn, f_out):
    if f_out.startswith('c_wavefront_lower') or f_out.startswith('c_wavefront_c17_cold'):
        return 'LOWER'
    if f_out.startswith('c_wavefront_lex'): return 'LEX'
    if f_out.startswith('c_wavefront_intern'): return 'INTERN'
    if f_out.startswith('c_wavefront_pp'): return 'PP'
    if f_out.startswith('c_wavefront_encode'): return 'ENCODE'
    if f_out.startswith('c_wavefront'): return 'DRIVER'
    return 'OTHER'

Stat = lambda: [0, 0, 0, 0, 0, 0, 0, 0, 0]  # ops, loads, stores, ld_dcmiss, ld_l2miss, ld_misslat(clipped), brn, misp, ld_faultlike
CLIP = 400
stage = collections.defaultdict(Stat)
region = collections.defaultdict(Stat)            # (stage, region)
site = collections.defaultdict(Stat)              # (stage, region, outer_fn, file, line)
fn_region = collections.defaultdict(Stat)         # (stage, region, outer_fn)
catstat = collections.defaultdict(Stat)           # (stage, category)
SEM = {'binds', 'member_l1', 'members', 'structs', 'struct_fields', 'arr_info', 'fn_sigs', 'fn_sig_ext_types', 'ident_ty_extra',
       'ident_sym_idx', 'ident_asm_off', 'tag_struct_id', 'fn_proto_idx', 'lazy_protos', 'lazy_structs', 'enum_const_pool',
       'i64_pool', 'i64_type', 'i64_is_ll', 'f64_pool', 'f64_kind', 'f64_ld_hi', 'syms', 'str_pool', 'ident_str_off',
       'ident_str_len', 'arr_ht_slots', 'vec_type_cache', 'sym_aliases', 'goto_labels', 'qfn', 'qfn_pids', 'qfn_ptys'}
SCOPE = {'undo', 'tag_undo', 'bind_dirty_ids', 'tag_dirty_ids', 'sym_dirty_ids', 'ty_extra_dirty_ids', 'member_l1_dirty', 'memb_dirty_sets'}
EXPR = {'expr_vstk', 'expr_ostk', 'expr_io', 'expr_cast_tys', 'call_leaf_vals', 'expr_ol_stk', 'addr_taken_ids'}
OUT = {'mops', 'text', 'raw_relocs', 'rodata', 'data_sec', 'label_off', 'patches', 'fn_fixups', 'relocs', 'elf_out', 'tdata', 'raw_bytes'}
def category(reg):
    if reg == 'stack': return 'STACK'
    if reg in ('kernel', 'novalid', 'other'): return reg.upper()
    if reg.startswith('T:'): return 'TOKENS'
    if reg.startswith('bin.rodata'): return 'LUT'
    if reg.startswith('bin'): return 'STATIC'
    kind, name = reg.split(':', 1)
    if name in SEM: return 'SEM_ENTRY' if kind == 'P' else 'SEM_BASEPTR'
    if name in SCOPE: return 'SCOPE'
    if name in EXPR: return 'EXPR'
    if name in OUT: return 'OUTPUT'
    if name.startswith('lazy_t') or name.startswith('inl_') or name in ('tok_kind', 'tok_data', 'tile', 'src'): return 'TOKENS'
    return 'STATE' if kind == 'E' else 'HEAP_OTHER'
novalid = 0
for r, d, d3, la in samples:
    if r >= 0x800000000000:
        st = 'KERNEL'; info = ('kernel', '', '', '', 0, 0)
    else:
        info = rip_info[r]; st = stage_of(info[0], info[1])
    ld = d3 & 1; sto = (d3 >> 1) & 1; dcmiss = (d3 >> 7) & 1; l2miss = (d3 >> 20) & 1
    valid = (d3 >> 17) & 1; lat = (d3 >> 32) & 0xffff
    brn = (d >> 37) & 1; misp = (d >> 36) & 1
    s = stage[st]; s[0] += 1; s[1] += ld; s[2] += sto; s[6] += brn; s[7] += misp
    if ld:
        s[3] += dcmiss; s[4] += dcmiss & l2miss; s[5] += min(lat, CLIP) if dcmiss else 0; s[8] += 1 if (dcmiss and lat >= CLIP) else 0
    if ld or sto:
        if not valid:
            novalid += 1; reg = 'novalid'
        else:
            reg = classify(la)
        cat = category(reg)
        for key, tab in (((st, cat), catstat), ((st, reg), region), ((st, reg, info[0]), fn_region), ((st, reg, info[0], info[3], info[4]), site)):
            t = tab[key]; t[1] += ld; t[2] += sto
            if ld:
                t[3] += dcmiss; t[4] += dcmiss & l2miss; t[5] += min(lat, CLIP) if dcmiss else 0; t[8] += 1 if (dcmiss and lat >= CLIP) else 0

def row(t):
    return '%.0f\t%.0f\t%.0f\t%.0f\t%.0f\t%.0f' % (t[1] * scale, t[2] * scale, t[3] * scale, t[4] * scale, t[5] * scale, t[8] * scale)
with open(os.path.join(out_dir, corpus + '.stages.tsv'), 'w') as f:
    f.write('stage\tsamples\tuops\tloads\tstores\tld_dcmiss\tld_l2miss\tld_misslat_cyc_clip400\tld_faultlike\tbranches\tmispredicts\n')
    tot = Stat()
    for st, t in sorted(stage.items(), key=lambda kv: -kv[1][0]):
        f.write('%s\t%d\t%.0f\t%s\t%.0f\t%.0f\n' % (st, t[0], t[0] * scale, row(t), t[6] * scale, t[7] * scale))
        for i in range(9): tot[i] += t[i]
    f.write('ALL\t%d\t%.0f\t%s\t%.0f\t%.0f\n' % (tot[0], tot[0] * scale, row(tot), tot[6] * scale, tot[7] * scale))
with open(os.path.join(out_dir, corpus + '.regions.tsv'), 'w') as f:
    f.write('stage\tregion\tload_samples\tloads\tstores\tld_dcmiss\tld_l2miss\tld_misslat_cyc_clip400\tld_faultlike\tloads_per_tok\n')
    for (st, reg), t in sorted(region.items(), key=lambda kv: (kv[0][0], -kv[1][1] - kv[1][2])):
        f.write('%s\t%s\t%d\t%s\t%.4f\n' % (st, reg, t[1], row(t), t[1] * scale / tokens))
with open(os.path.join(out_dir, corpus + '.categories.tsv'), 'w') as f:
    f.write('stage\tcategory\tload_samples\tloads\tstores\tld_dcmiss\tld_l2miss\tld_misslat_cyc_clip400\tld_faultlike\tloads_per_tok\n')
    for (st, cat), t in sorted(catstat.items(), key=lambda kv: (kv[0][0], -kv[1][1] - kv[1][2])):
        f.write('%s\t%s\t%d\t%s\t%.4f\n' % (st, cat, t[1], row(t), t[1] * scale / tokens))
with open(os.path.join(out_dir, corpus + '.fn_regions.tsv'), 'w') as f:
    f.write('stage\tregion\tfunction\tload_samples\tloads\tstores\tld_dcmiss\tld_l2miss\tld_misslat_cyc_clip400\tld_faultlike\n')
    for (st, reg, fn), t in sorted(fn_region.items(), key=lambda kv: (kv[0][0], kv[0][1], -kv[1][1] - kv[1][2])):
        if t[1] + t[2] >= 3:
            f.write('%s\t%s\t%s\t%d\t%s\n' % (st, reg, fn, t[1], row(t)))
with open(os.path.join(out_dir, corpus + '.sites.tsv'), 'w') as f:
    f.write('stage\tregion\tfunction\tfile\tline\tload_samples\tloads\tstores\tld_dcmiss\tld_l2miss\tld_misslat_cyc_clip400\tld_faultlike\n')
    for (st, reg, fn, fl, ln), t in sorted(site.items(), key=lambda kv: (kv[0][0], kv[0][1], -kv[1][1] - kv[1][2])):
        if t[1] + t[2] >= 5:
            f.write('%s\t%s\t%s\t%s\t%d\t%d\t%s\n' % (st, reg, fn, fl, ln, t[1], row(t)))
print(corpus, 'samples', len(samples), 'unique user rips', len(rip_list), 'mem ops without valid address', novalid)
