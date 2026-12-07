#!/usr/bin/env python3
# Lists for the whole-archive reader's gate: python3 mklists.py DIRECTORY FILE... writes DIRECTORY/N-K.txt, each at
# most 16 archives to read N times in a row, N scaled so that a run of a file is about 16 million cycles.
import os, struct, sys

def shape(path):
    data = open(path, 'rb').read()
    if data[:8] not in (b'!<arch>\n', b'!<thin>\n'):
        return None
    thin = data[:8] == b'!<thin>\n'
    offset = 8
    members = 0
    symbols = 0
    while offset + 60 <= len(data):
        header = data[offset:offset + 60]
        text = header[48:58].rstrip(b' ')
        if header[58:60] != b'`\n' or not text.isdigit():
            break
        size = int(text)
        special = header[:2] in (b'/ ', b'//') or header[:8] == b'/SYM64/ '
        if header[:2] == b'/ ' and size >= 4 and symbols == 0:
            symbols = struct.unpack('>I', data[offset + 60:offset + 64])[0] if offset + 64 <= len(data) else 0
        if header[:8] == b'/SYM64/ ' and size >= 8 and symbols == 0:
            symbols = struct.unpack('>Q', data[offset + 60:offset + 68])[0] if offset + 68 <= len(data) else 0
        members += 0 if special else 1
        offset += 60 + (0 if thin and not special else size + (size & 1))
    return members, min(symbols, len(data))

def main():
    directory = sys.argv[1]
    os.makedirs(directory, exist_ok=True)
    buckets = {}
    for path in sys.argv[2:]:
        found = shape(path)
        if found is None:
            continue
        estimate = 150 + 60 * found[0] + 30 * found[1]
        reads = 16
        while reads < 65536 and reads * 2 * estimate <= 16000000:
            reads *= 2
        buckets.setdefault(reads, []).append(path)
    for reads in sorted(buckets):
        paths = buckets[reads]
        for k in range(0, len(paths), 16):
            with open(os.path.join(directory, '%d-%d.txt' % (reads, k // 16)), 'w') as out:
                out.write(''.join(p + '\n' for p in paths[k:k + 16]))
    print(sum(len(v) for v in buckets.values()), 'archives in', len(os.listdir(directory)), 'lists')

main()
