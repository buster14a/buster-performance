# tables.py ROOT...: every relocatable ELF object under the roots (files, and members of ar archives, thin ones
# skipped): whether its section names' table and its symbol table's string table end with a NUL, which is what the
# foreign linker's vector header and symbol passes ask before they read an object (buster#3453).
import os, struct, sys
objects = 0
archives = 0
members = 0
no_names = 0
no_symtab = 0
names_open = []
strings_open = []
empty_strings = 0
def check(data, where):
    global objects, no_names, no_symtab, empty_strings
    if len(data) < 64 or data[:4] != b'\x7fELF' or data[4] != 2 or data[5] != 1 or struct.unpack_from('<H', data, 16)[0] != 1:
        return
    shoff, = struct.unpack_from('<Q', data, 40)
    shentsize, shnum, shstrndx = struct.unpack_from('<HHH', data, 58)
    if shoff == 0 or shentsize != 64:
        return
    if shnum == 0 or shstrndx == 0xffff:
        if shoff + 64 > len(data):
            return
        first = struct.unpack_from('<IIQQQQIIQQ', data, shoff)
        shnum = first[5] if shnum == 0 else shnum
        shstrndx = first[6] if shstrndx == 0xffff else shstrndx
    if shoff + shnum * 64 > len(data):
        return
    objects += 1
    headers = [struct.unpack_from('<IIQQQQIIQQ', data, shoff + i * 64) for i in range(shnum)]
    if shstrndx == 0 or shstrndx >= shnum:
        no_names += 1
    else:
        h = headers[shstrndx]
        if h[5] == 0 or h[4] + h[5] > len(data) or data[h[4] + h[5] - 1] != 0:
            names_open.append(where)
    symtabs = [h for h in headers if h[1] == 2]
    if not symtabs:
        no_symtab += 1
    for h in symtabs:
        if 0 < h[6] < shnum:
            s = headers[h[6]]
            if s[5] == 0:
                empty_strings += 1
                strings_open.append(where)
            elif s[4] + s[5] > len(data) or data[s[4] + s[5] - 1] != 0:
                strings_open.append(where)
def archive(data, path):
    global archives, members
    archives += 1
    at = 8
    while at + 60 <= len(data):
        name = data[at:at + 16]
        try:
            size = int(data[at + 48:at + 58].decode().strip())
        except ValueError:
            break
        body = data[at + 60:at + 60 + size]
        if not name.startswith(b'/ ') and not name.startswith(b'// ') and not name.startswith(b'/SYM64/'):
            members += 1
            check(body, f'{path}({name.decode(errors="replace").strip()})')
        at += 60 + size + (size & 1)
for root in sys.argv[1:]:
    for directory, _, files in os.walk(root):
        for file in files:
            path = os.path.join(directory, file)
            if os.path.islink(path) or not (file.endswith('.o') or file.endswith('.a')):
                continue
            try:
                data = open(path, 'rb').read()
            except OSError:
                continue
            if data[:8] == b'!<arch>\n':
                archive(data, path)
            elif not data.startswith(b'!<thin>\n'):
                check(data, path)
print(f'{objects} relocatable objects ({archives} archives, {members} members)')
print(f'{no_names} without a section names table, {no_symtab} without a symbol table')
print(f'{len(names_open)} whose section names do not end with a NUL')
print(f'{len(strings_open)} whose symbol names do not end with a NUL ({empty_strings} of them empty tables)')
for where in (names_open + strings_open)[:40]:
    print('  ' + where)
