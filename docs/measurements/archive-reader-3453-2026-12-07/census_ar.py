#!/usr/bin/env python3
# Which archives the whole-archive reader's vector path took before #3453's change, and which it left to the exact
# path, by what they are: python3 census_ar.py FILE... prints a line an archive and the counts.
import struct, sys

def number(field):
    text = field.rstrip(b' ')
    if not text or not text.isdigit() or b' ' in text:
        return None
    return int(text)

def classify(path):
    data = open(path, 'rb').read()
    if data[:8] not in (b'!<arch>\n', b'!<thin>\n'):
        return None
    thin = data[:8] == b'!<thin>\n'
    offset = 8
    members = []
    specials = []
    index = None
    damaged = False
    odd = False
    while offset < len(data):
        header = data[offset:offset + 60]
        if len(header) < 60 or header[58:60] != b'`\n':
            damaged = True
            break
        size = number(header[48:58])
        if size is None:
            damaged = True
            break
        name = header[:16]
        special = name.startswith(b'/ ') or name.startswith(b'/SYM64/ ') or name.startswith(b'// ')
        if special:
            specials.append((len(members), offset))
            if not name.startswith(b'// '):
                index = (4 if name.startswith(b'/ ') else 8, offset, size, len(members))
        else:
            odd = odd or name[:1] == b'#' or (name[:1] == b'/' and name[1:2] in (b' ', b'/', b'S'))
            members.append(offset)
        inline = size if (special or not thin) else 0
        offset += 60 + inline + (inline & 1)
    late = any(before != 0 for before, _ in specials) or len(specials) > 3
    kind = 'vector'
    entries = 0
    indexed = set()
    if damaged:
        kind = 'damaged'
    elif index is None:
        kind = 'no index'
    else:
        width, at, size, _ = index
        table = data[at + 60:at + 60 + size]
        entries = int.from_bytes(table[:width], 'big') if len(table) >= width else 0
        offsets = [int.from_bytes(table[width + i * width:width + (i + 1) * width], 'big') for i in range(entries)]
        indexed = set(offsets)
        if entries == 0:
            kind = 'empty index'
        elif any(offsets[i] > offsets[i + 1] for i in range(len(offsets) - 1)):
            kind = 'index out of order'
        elif late:
            kind = 'special member past the first'
        elif odd:
            kind = 'odd name'
    return kind, thin, len(members), entries, len(members) - len(indexed & set(members)), len(data)

counts = {}
for path in sys.argv[1:]:
    try:
        result = classify(path)
    except OSError:
        continue
    if result is None:
        continue
    kind, thin, members, entries, unindexed, size = result
    counts[kind] = counts.get(kind, 0) + 1
    print(f'{kind}\t{"thin" if thin else "regular"}\t{members} members\t{entries} entries\t{unindexed} without a symbol\t{size} bytes\t{path}')
print('# ' + ', '.join(f'{count} {kind}' for kind, count in sorted(counts.items())))
