# attribute.py pages MAP | samples MAP SAMPLES[,SAMPLES...] PERIOD RUNS   (SAMPLES: "addr data_src weight ip symbol" lines, text or .zst)
# Attributes present pages, or IBS load/store samples by data address, to the engine's tables (the map a census driver wrote).
import sys, bisect, collections, subprocess
CURSORS = {'tok_kind', 'tok_data', 'src', 'cur_param_ids', 'cur_param_types', 'fail_reason', 'hdr_replay_var', 'last_pre_ent', 'hdr_cache_dir',
           'elf_map_path', 'elf_slab_out', 'tile.kind', 'tile.data', 'tile.tok_len', 'lazy_tile.kind', 'lazy_tile.data', 'lazy_tile.tok_len',
           'tile', 'lazy_tile', 'src_arena_raw', 'elf_map', 'elf_out', 'text'}
CLASSES = [
    ('source text (unit and headers)', ['src_arena', '<file>']),
    ('output streams', ['output', 'text', 'elf_out', 'relocs', 'data_relocs', 'syms', 'sym_remap', 'data_sec', 'rodata', 'tdata', 'raw_byte_buf', 'raw_bytes', 'tls_relocs', 'raw_relocs', 'sym_aliases']),
    ('token window (tile, raw and lazy tiles)', ['tile.', 'lazy_tile.', 'pp_work_in', 'pp_work_out', 'pp_spill', 'pp_tmpl_buf']),
    ('name store (hash sets, strings)', ['t1_sets', 't1s_sets', 't1_long', 'l2_idents', 'str_pool', 'ident_str_off', 'ident_str_len']),
    ('per-identifier columns', ['binds', 'mac_fast_id', 'ident_sym_idx', 'ident_mac_ver', 'ident_asm_off', 'tag_struct_id', 'macro_of_ident', 'fn_proto_idx', 'ident_ty_extra', 'is_macro_bits', 'is_defined_bits', 'defined_bloom']),
    ('macro store', ['macros', 'mac_fast', 'pp_tok_', 'macro_', 'pp_plan', 'pp_tmpls', 'pp_bc', 'pp_param_ids', 'pp_hs_pool', 'pp_flat_deps', 'predef_snap', 'pp_exp_frames', 'pp_skip_deep']),
    ('types, members, signatures, literals', ['structs', 'struct_fields', 'members', 'member_l1', 'fn_sigs', 'fn_sig_ext_types', 'arr_', 'lazy_structs', 'lazy_protos', 'lazy_tok_', 'lazy_saved_locals', 'i64_', 'f64_', 'enum_const_pool', 'vec_type_cache']),
    ('deferred bodies', ['inl_']),
    ('per-function state', ['mops', 'label_off', 'patches', 'switch_cases', 'qfn', 'expr_', 'ctrl', 'undo', 'tag_undo', 'goto_labels', 'label_data_fixups', 'fn_fixups', 'switch_stack', 'call_leaf_vals', 'param_', 'def_param_', 'addr_taken_ids', 'keep_fn_ids']),
    ('headers and files', ['vfs_', 'hdr_', 'cur_dir_', 'inc_', 'dep_', 'sys_inc_buf', 'src_dir', 'out_dir']),
    ('engine struct, other', ['engine', '(after']),
    ('stack', ['<[stack]']),
    ('compiler binary', ['<cc-']),
]
def cls(name):
    first = name.split('+')[0] if not name.startswith('[') else (name.split('+')[1] if '+' in name else name)
    if first.startswith('src_arena'): return CLASSES[0][0]
    for c, pre in CLASSES:
        for p in pre:
            if first == p or (p.endswith(('.', '_', '<file>')) and first.startswith(p)) or (p in ('<[stack]', '<cc-', '(after') and first.startswith(p)) or (p == '<file>' and first.startswith('<') and not first.startswith(('<anon', '<[', '<cc-'))):
                return c
            if p[-1] not in '._' and first.startswith(p) and p in ('macros', 'mac_fast', 'structs', 'members', 'binds', 'engine', 'mops', 'qfn', 'ctrl', 'undo', 'patches'):
                return c
    return 'unattributed'
def zstd_text(path):
    if not path.endswith('.zst'): return open(path).read()
    try:
        import zstandard
        return zstandard.ZstdDecompressor().stream_reader(open(path, 'rb')).read().decode()
    except ImportError:
        return subprocess.run(['zstd', '-dc', path], capture_output=True, text=True).stdout
def load(path):
    tabs = {}; sized = {}; counts = {}; maps = []; runs = []; ptr = {}
    for l in open(path):
        f = l.split()
        if not f: continue
        if f[0] == 'P':
            a = int(f[2], 16); ptr[f[1]] = a
            if a and f[1] not in CURSORS: tabs.setdefault(a, []).append(f[1])
        elif f[0] in 'AE':
            a = int(f[2], 16); tabs.setdefault(a, []).append(f[1]); sized[a] = max(sized.get(a, 0), int(f[3]))
        elif f[0] == 'C': counts[f[1]] = int(f[2])
        elif f[0] == 'S':
            b = int(f[2], 16)
            if b: tabs.setdefault(b + int(f[4]), []).append(f'[{f[1]}: unused tail]')
        elif f[0] == 'M':
            a, b = (int(x, 16) for x in f[1].split('-'))
            maps.append((a, b, f[2], f[6] if len(f) > 6 else 'anon'))
        elif f[0] == 'R': runs.append((int(f[1], 16), int(f[2])))
    return tabs, sized, counts, maps, runs, ptr
class Attr:
    def __init__(self, tabs, sized, counts, maps, ptr):
        self.bases = sorted(tabs); self.tabs = tabs; self.sized = sized
        self.maps = sorted(maps); self.mstarts = [m[0] for m in self.maps]
        self.arena = (ptr.get('src_arena', 0), ptr.get('src_arena', 0) + counts.get('src_arena_cap', 0))
        out = ptr.get('elf_map', 0) or ptr.get('elf_out', 0)
        self.out = (out, out + max(counts.get('elf_map_cap', 0), counts.get('elf_out_cap', 0))) if out else (0, 0)
        self.cache = {}; self.ptr = ptr
    def mapping(self, addr):
        i = bisect.bisect_right(self.mstarts, addr) - 1
        return self.maps[i] if i >= 0 and addr < self.maps[i][1] else None
    def name(self, addr):
        page = addr >> 6
        r = self.cache.get(page)
        if r is None: r = self.cache[page] = self._name(addr)
        return r
    def _name(self, addr):
        m = self.mapping(addr)
        if self.out[0] <= addr < self.out[1]: return 'output'
        if self.arena[0] <= addr < self.arena[1]:
            # The arena's second half (BUSTER_WF_VFS_ARENA_BASE on) holds copied header text, and for some units l2_idents and the raw tile's data.
            if addr >= self.arena[0] + (96 << 20):
                l2 = self.ptr.get('l2_idents', 0); alt = self.ptr.get('tile.alt_data', 0)
                if l2 <= addr < l2 + 4096 * 64: return 'l2_idents'
                if self.arena[0] < alt <= addr: return 'tile.alt_data+tile.buf1_data'
                return 'src_arena (header text)' if m is None or m[3] == 'anon' else f'<{m[3].split("/")[-1]} {m[2]}>'
            return 'src_arena' if m is None or m[3] in ('anon',) else f'<{m[3].split("/")[-1]} {m[2]}>'
        if m is None: return '(unmapped at exit)'
        i = bisect.bisect_right(self.bases, addr) - 1
        if i >= 0 and self.bases[i] >= m[0]:
            b = self.bases[i]; nm = '+'.join(self.tabs[b])
            if b in self.sized and addr >= b + self.sized[b] and 'engine' not in nm: return f'(after {nm})'
            return nm
        return f'<{m[3].split("/")[-1]} {m[2]}>'
def table(rows, cols, top):
    by_class = collections.defaultdict(lambda: [0] * len(cols)); by_tab = collections.defaultdict(lambda: [0] * len(cols))
    for name, vals in rows.items():
        c = cls(name)
        for i, v in enumerate(vals): by_class[c][i] += v; by_tab[name][i] += v
    tot = [sum(v[i] for v in by_class.values()) for i in range(len(cols))]
    fmt = lambda v: ' '.join(f'{x:12.1f}' if isinstance(x, float) else f'{x:12d}' for x in v)
    print(f'{"class":44s}' + ' '.join(f'{c:>12s}' for c in cols))
    for c, v in sorted(by_class.items(), key=lambda kv: -kv[1][top]): print(f'{c:44s}{fmt(v)}')
    print(f'{"total":44s}{fmt(tot)}')
    print(f'\n{"table":44s}' + ' '.join(f'{c:>12s}' for c in cols))
    for n, v in sorted(by_tab.items(), key=lambda kv: -kv[1][top])[:45]: print(f'{n[:43]:44s}{fmt(v)}')
if __name__ == '__main__':
    mode = sys.argv[1]
    tabs, sized, counts, maps, runs, ptr = load(sys.argv[2])
    at = Attr(tabs, sized, counts, maps, ptr)
    if mode == 'pages':
        rows = collections.defaultdict(lambda: [0])
        for a, n in runs:
            for p in range(a, a + n * 4096, 4096): rows[at.name(p)][0] += 4
        table(rows, ['KiB present'], 0)
    else:
        period = int(sys.argv[4]); nruns = int(sys.argv[5]); scale = period / nruns / 1000.0
        # columns: loads, loads served from L2 or a fill buffer, from L3, from memory, serial stall bound (fills times the level's median latency), stores
        rows = collections.defaultdict(lambda: [0.0] * 7); lvls = collections.Counter(); by_sym = collections.defaultdict(lambda: [0.0] * 3)
        lines = collections.defaultdict(set)
        wl3 = []; wram = []
        txt = ''.join(zstd_text(f) for f in sys.argv[3].split(','))
        for l in txt.split('\n'):
            f = l.split()
            if len(f) < 5 or f[4] == 'wf_m0_dump' or f[4] == 'wf_m0_tile': continue
            addr = int(f[0], 16); ds = int(f[1], 16); w = int(f[2]); nm = at.name(addr)
            op = ds & 0x1f; lvl = (ds >> 5) & 0x3fff
            r = rows[nm]
            if op & 0x4: r[6] += scale; continue      # store
            if not op & 0x2: continue
            hit = lvl & 0x2; miss = lvl & 0x4
            l1 = lvl & 0x8; lfb = lvl & 0x10; l2 = lvl & 0x20; l3 = lvl & 0x40; ram = lvl & (0x80 | 0x100 | 0x200 | 0x400)
            r[0] += scale
            key = 'L1' if l1 else 'LFB' if lfb else 'L2' if l2 else 'L3' if l3 else 'RAM' if ram else 'N/A'
            lvls[key] += 1
            if l2 or lfb: r[1] += scale
            if l3: wl3.append(w)
            if ram and not l3: wram.append(w)
            if l3: r[2] += scale; r[4] += w * scale; by_sym[f[4]][0] += scale; by_sym[f[4]][2] += w * scale; lines[nm].add(addr >> 6)
            if ram and not l3: r[3] += scale; r[5] += w * scale; by_sym[f[4]][1] += scale; by_sym[f[4]][2] += w * scale; lines[nm].add(addr >> 6)
        wl3.sort(); wram.sort()
        m3 = wl3[len(wl3) // 2] if wl3 else 0; mr = wram[len(wram) // 2] if wram else 0
        q = lambda v, f: v[min(len(v) - 1, int(len(v) * f))] if v else 0
        print(f'latency of loads served from L3: p10 {q(wl3, .1)} p50 {m3} p90 {q(wl3, .9)} p99 {q(wl3, .99)} cycles; share over 1,000 cycles (a page fault under the load) {sum(1 for x in wl3 if x > 1000) / max(1, len(wl3)):.1%}')
        print(f'latency of loads served from memory: p10 {q(wram, .1)} p50 {mr} p90 {q(wram, .9)} p99 {q(wram, .99)} cycles; share over 1,000 cycles {sum(1 for x in wram if x > 1000) / max(1, len(wram)):.1%}')
        for r in rows.values(): r[4] = r[2] * m3 + r[3] * mr; r[5] = 0.0
        for v in by_sym.values(): v[2] = v[0] * m3 + v[1] * mr
        print(f'samples by level: {dict(lvls)}; one sample is {scale * 1000:.0f} loads a compile; columns are thousands a compile')
        table(rows, ['loads K', 'from L2 K', 'from L3 K', 'from mem K', 'bound Kcyc', '-', 'stores K'], 4)
        print('\nfunction                                      from L3 K   from mem K    bound Kcyc')
        for s, v in sorted(by_sym.items(), key=lambda kv: -kv[1][2])[:25]: print(f'{s[:43]:44s}{v[0]:10.1f} {v[1]:12.1f} {v[2]:13.1f}')
