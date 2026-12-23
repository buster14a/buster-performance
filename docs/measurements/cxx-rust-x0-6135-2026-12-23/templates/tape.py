"""Checks that a tape's token numbers are the answer key's. usage: tape.py TAPE KEY   (also a module: read(path))"""
import array
import sys


def read(path):
    raw = open(path, 'rb').read()
    magic, tokens, names, size = array.array('I', raw[:16])
    assert magic == 0x30584354
    at = 16
    kinds = raw[at:at + tokens]
    at += (tokens + 3) & ~3
    data = array.array('I', raw[at:at + 4 * tokens])
    at += 4 * tokens
    place = array.array('I', raw[at:at + 4 * (names + 1)])
    at += 4 * (names + 1)
    text = [raw[at + place[i]:at + place[i + 1]].decode() for i in range(names)]
    return kinds, data, text


def main():
    kinds, data, text = read(sys.argv[1])
    checked = wrong = 0
    total = 0
    for line in open(sys.argv[2]):
        f = line.split()
        if f[0] == 'T':
            total = int(f[1])
        elif f[0] == 'F' and f[5].isidentifier() and f[5] != 'operator' and int(f[4]) >= 0:
            checked += 1
            wrong += kinds[int(f[4])] != 1 or text[data[int(f[4])]] != f[5]
        elif f[0] == 'C':
            checked += 1
            wrong += kinds[int(f[2])] != 18 or data[int(f[2])] != int(f[3])
    print(f'{sys.argv[1].split("/")[-1]}: {len(kinds)} tokens, clang {total}; {checked} functions and classes found at their numbers, {wrong} not')
    return 0 if total == len(kinds) and wrong == 0 else 1


if __name__ == '__main__':
    sys.exit(main())
