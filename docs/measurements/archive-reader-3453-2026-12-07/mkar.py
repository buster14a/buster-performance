#!/usr/bin/env python3
# Archives of each shape at each size, for the whole-archive reader's gate: python3 mkar.py DIRECTORY writes
# SHAPE-N.a for N members:
#   ar         as ar writes one: a 32-bit index in archive order, a symbol a member, short names
#   ar3        three symbols a member and none for each eighth member, long names from the table
#   noindex    no index (ar rcS)
#   unordered  ar's, its index's entries reversed
#   late       ar3's, its index and its table of names after the members
import os, struct, sys

SIZES = [1, 2, 3, 4, 6, 8, 12, 16, 24, 32, 48, 64, 96, 128, 192, 256, 512, 1024, 2048, 4096]

def header(name, size):
    return (name.ljust(16) + '0'.ljust(12) + '0'.ljust(6) + '0'.ljust(6) + '644'.ljust(8) + str(size).ljust(10) + '`\n').encode()

def member(name, body):
    return header(name, len(body)) + body + (b'\n' if len(body) & 1 else b'')

def build(shape, count):
    bodies = [bytes(64 + 2 * (i % 7)) for i in range(count)]
    long_names = shape in ('ar3', 'late')
    table = b''
    names = []
    for i in range(count):
        if long_names:
            names.append('/%d' % len(table))
            table += ('a_long_member_name_%05d.o/\n' % i).encode()
        else:
            names.append('m%05d.o/' % i)
    symbols = []
    for i in range(count):
        if shape in ('ar3', 'late'):
            if i % 8 != 7:
                symbols += [(i, 'symbol_%d_of_member_%d' % (k, i)) for k in range(3)]
        elif shape != 'noindex':
            symbols.append((i, 'symbol_of_member_%d' % i))
    if shape == 'unordered':
        symbols.reverse()
    index_size = 4 + 4 * len(symbols) + sum(len(name) + 1 for _, name in symbols)
    has_index = shape != 'noindex' and (count != 0)
    front = 8
    if shape != 'late':
        front += (60 + index_size + (index_size & 1)) if has_index else 0
        front += (60 + len(table) + (len(table) & 1)) if table else 0
    offsets = []
    offset = front
    for body in bodies:
        offsets.append(offset)
        offset += 60 + len(body) + (len(body) & 1)
    index = struct.pack('>I', len(symbols)) + b''.join(struct.pack('>I', offsets[m]) for m, _ in symbols) + b''.join(name.encode() + b'\0' for _, name in symbols)
    assert len(index) == index_size
    specials = b''
    if has_index:
        specials += member('/', index)
    if table:
        specials += member('//', table)
    body = b''.join(member(names[i], bodies[i]) for i in range(count))
    if shape == 'late':
        # The table of names before the members that use it would be a first special member: both go after them, so
        # the members' names are the file's last table's.
        return b'!<arch>\n' + body + (member('//', table) if table else b'') + (member('/', index) if has_index else b'')
    return b'!<arch>\n' + specials + body

directory = sys.argv[1]
os.makedirs(directory, exist_ok=True)
for shape in ('ar', 'ar3', 'noindex', 'unordered', 'late'):
    for count in SIZES:
        open(os.path.join(directory, '%s-%d.a' % (shape, count)), 'wb').write(build(shape, count))
open(os.path.join(directory, 'empty-0.a'), 'wb').write(b'!<arch>\n')
