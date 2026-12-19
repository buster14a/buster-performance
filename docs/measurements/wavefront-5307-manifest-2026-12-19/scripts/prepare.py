import os, shutil, glob

root = os.path.expanduser('~/buster-fast-bench/5307-opencode')
lua_dir = '/home/david/buster-fast-bench/census-5227-5261/corpora/lua-5.4.8/src'
corp = '/var/lib/buster-9700x/corpora/preprocessor-391e729af658'
m = corp + '/libc/musl'

def mkdir(p):
    os.makedirs(p, exist_ok=True)

# Lua direct lists.
mkdir(root + '/work/lua/out')
mkdir(root + '/work/lua-one/out')
lua_files = sorted(f for f in glob.glob(lua_dir + '/*.c') if os.path.basename(f) != 'luac.c')
assert len(lua_files) == 33, len(lua_files)
def write_list(path, entries, outpfx='out'):
    with open(path, 'w') as f:
        for i, src in enumerate(entries):
            base = os.path.basename(src)[:-2]
            obj = f'{outpfx}/{base}.o'
            dep = f'{outpfx}/{base}.d'
            f.write(f'{src}\t{obj}\t{dep}\t{obj}\tr{i:04d}\n')
write_list(root + '/work/lua-list.tsv', lua_files)
write_list(root + '/work/lua-one-list.tsv', [f for f in lua_files if os.path.basename(f) == 'lapi.c'])
with open(root + '/work/lua.flags', 'w') as f:
    f.write('-w\n-std=gnu99\n-DLUA_COMPAT_5_3\n-DLUA_USE_LINUX\n-MD\n')

# Musl direct list, unique basenames as the campaign's 1,336-unit list.
seen = set()
musl_files = []
for pass_no in (0, 1):
    subs = sorted(glob.glob(m + '/src/*'))
    for sub in subs:
        d = sub + '/x86_64' if pass_no == 0 else sub
        if not os.path.isdir(d):
            continue
        for f in sorted(glob.glob(d + '/*.c')):
            b = os.path.basename(f)
            if b not in seen:
                seen.add(b)
                musl_files.append(f)
assert len(musl_files) == 1336, len(musl_files)
mkdir(root + '/work/musl/out')
mkdir(root + '/work/musl-one/out')
write_list(root + '/work/musl-list.tsv', musl_files)
write_list(root + '/work/musl-one-list.tsv', [f for f in musl_files if f.endswith('/src/stdio/printf.c')])
musl_flags = ['-w', '-std=c99', '-nostdinc', '-ffreestanding', '-D_XOPEN_SOURCE=700', '-MD',
              f'-I{m}/arch/x86_64', f'-I{m}/arch/generic',
              f'-I{corp}/musl-generated/obj/src/internal', f'-I{m}/src/include', f'-I{m}/src/internal',
              f'-I{corp}/musl-generated/obj/include', f'-I{m}/include']
with open(root + '/work/musl.flags', 'w') as f:
    f.write('\n'.join(musl_flags) + '\n')

# GNU Make clean/incremental graphs: Lua 33 and musl 1,336.
CC = root + '/bin/buster-wf-cc'
def make_lua():
    d = root + '/work/make-lua'
    if os.path.exists(d): shutil.rmtree(d)
    mkdir(d + '/src'); mkdir(d + '/out'); mkdir(d + '/job')
    for p in glob.glob(lua_dir + '/*.c') + glob.glob(lua_dir + '/*.h'):
        if os.path.basename(p) == 'luac.c': continue
        shutil.copy2(p, d + '/src/' + os.path.basename(p))
    srcs = [f'src/{os.path.basename(f)}' for f in lua_files]
    lines = []
    lines.append(f'CC := {CC}')
    lines.append('MANIFEST := batch.manifest')
    lines.append('SRCS := ' + ' '.join(srcs))
    lines.append('STAMPS := $(patsubst src/%.c,job/%.stamp,$(SRCS))')
    lines.append('OBJS := $(patsubst src/%.c,out/%.o,$(SRCS))')
    lines.append('DEPS := $(addsuffix .d,$(OBJS))')
    lines.append('$(file >$(MANIFEST),#buster-wf-manifest-v1)')
    lines.append('all: .batch')
    lines.append('job/%.stamp: src/%.c')
    lines.append('\t$(file >>$(MANIFEST),job job/$*.stamp)')
    lines.append('\t$(file >>$(MANIFEST),src $<)')
    lines.append('\t$(file >>$(MANIFEST),obj out/$*.o)')
    lines.append('\t$(file >>$(MANIFEST),dep out/$*.o.d)')
    lines.append('\t$(file >>$(MANIFEST),target job/$*.stamp)')
    lines.append('\t$(file >$@,)')
    lines.append('.batch: $(STAMPS)')
    lines.append(f'\t@$(CC) -Isrc -w -std=gnu99 -DLUA_COMPAT_5_3 -DLUA_USE_LINUX -MD @$(MANIFEST) --manifest-report report.bin || {{ rm -f $(STAMPS); exit 1; }}')
    lines.append('\t@touch $@')
    lines.append('-include $(DEPS)')
    with open(d + '/Makefile', 'w') as f:
        f.write('\n'.join(lines) + '\n')

def make_musl():
    d = root + '/work/make-musl'
    if os.path.exists(d): shutil.rmtree(d)
    mkdir(d)
    shutil.copytree(m, d + '/musl')
    shutil.copytree(corp + '/musl-generated', d + '/musl-generated')
    rels = []
    for f in musl_files:
        rel = f[len(m)+1:]
        rels.append(rel)
        for base in ('out/', 'job/'):
            mkdir(os.path.dirname(d + '/' + base + rel))
    srcs = ['musl/' + rel for rel in rels]
    lines = []
    lines.append(f'CC := {CC}')
    lines.append('MANIFEST := batch.manifest')
    lines.append('SRCS := ' + ' '.join(srcs))
    lines.append('STAMPS := $(patsubst musl/%.c,job/%.stamp,$(SRCS))')
    lines.append('OBJS := $(patsubst musl/%.c,out/%.o,$(SRCS))')
    lines.append('DEPS := $(addsuffix .d,$(OBJS))')
    lines.append('$(file >$(MANIFEST),#buster-wf-manifest-v1)')
    lines.append('all: .batch')
    lines.append('job/%.stamp: musl/%.c')
    lines.append('\t$(file >>$(MANIFEST),job job/$*.stamp)')
    lines.append('\t$(file >>$(MANIFEST),src $<)')
    lines.append('\t$(file >>$(MANIFEST),obj out/$*.o)')
    lines.append('\t$(file >>$(MANIFEST),dep out/$*.o.d)')
    lines.append('\t$(file >>$(MANIFEST),target job/$*.stamp)')
    lines.append('\t$(file >$@,)')
    lines.append('.batch: $(STAMPS)')
    flags = ' '.join(musl_flags)
    lines.append(f'\t@$(CC) {flags} @$(MANIFEST) --manifest-report report.bin || {{ rm -f $(STAMPS); exit 1; }}')
    lines.append('\t@touch $@')
    lines.append('-include $(DEPS)')
    with open(d + '/Makefile', 'w') as f:
        f.write('\n'.join(lines) + '\n')

make_lua()
make_musl()
print('prepared lua', len(lua_files), 'musl', len(musl_files))
