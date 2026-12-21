# setknob.py IN OUT MODE: copies the experiment's driver with the mode word (wf_x_spell_mode, .data) set to 0x57040000 | MODE.
import sys, struct, subprocess, shutil, os
src, dst, mode = sys.argv[1], sys.argv[2], int(sys.argv[3])
addr = int([l for l in subprocess.check_output(['nm', src], text=True).split('\n') if l.endswith(' wf_x_spell_mode')][0].split()[0], 16)
d = bytearray(open(src, 'rb').read())
shoff, = struct.unpack_from('<Q', d, 0x28); shentsize, shnum = struct.unpack_from('<HH', d, 0x3a)
off = None
for i in range(shnum):
    typ, flags, a, o, size = struct.unpack_from('<IQQQQ', d, shoff + i * shentsize + 4)
    if typ == 1 and a <= addr < a + size: off = o + addr - a
old, = struct.unpack_from('<I', d, off)
assert old >> 16 == 0x5704, hex(old)
struct.pack_into('<I', d, off, 0x57040000 | mode)
open(dst, 'wb').write(d); os.chmod(dst, 0o755)
print(dst, 'mode', mode, 'at file offset', hex(off))
