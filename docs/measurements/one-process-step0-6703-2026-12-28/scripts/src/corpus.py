"""The two corpora, as wf_bench's corpora.h pins them: units in the order of their paths, objects in the project's own directories."""
import os
MUSL_FLAGS = ['-w', '-std=c99', '-nostdinc', '-ffreestanding', '-D_XOPEN_SOURCE=700', '-I@c/libc/musl/arch/x86_64', '-I@c/libc/musl/arch/generic',
              '-I@c/musl-generated/obj/src/internal', '-I@c/libc/musl/src/include', '-I@c/libc/musl/src/internal', '-I@c/musl-generated/obj/include', '-I@c/libc/musl/include']
LUA_FLAGS = ['-w', '-std=gnu99', '-DLUA_COMPAT_5_3', '-DLUA_USE_LINUX']
def files(d): return sorted(f for f in os.listdir(d) if f.endswith('.c') and os.path.isfile(os.path.join(d, f))) if os.path.isdir(d) else []
def load(name, root, lua):
    """[(source, object)], flags"""
    if name == 'lua':
        return [(f'{lua}/{f}', f'obj/{f[:-2]}.o') for f in files(lua) if f != 'luac.c'], LUA_FLAGS
    top = f'{root}/libc/musl/src'; seen = set(); units = []
    for sub in ('/x86_64', ''):                      # musl's x86_64 sources stand in for the generic ones of the same name
        for d in sorted(os.listdir(top)):
            for f in files(f'{top}/{d}{sub}'):
                if f not in seen:
                    seen.add(f); units.append(f'{d}{sub}/{f}')
    units.sort()
    return [(f'{top}/{u}', f'obj/src/{u[:-2]}.o') for u in units], [f.replace('@c', root) for f in MUSL_FLAGS]
