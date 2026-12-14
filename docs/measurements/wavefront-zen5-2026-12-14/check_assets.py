"""Check the individual named RAD byte arrays, allowing different section alignment."""
import hashlib
from pathlib import Path
import re
import sys

source = Path(sys.argv[1]).read_text()
log = Path(sys.argv[2]).read_text()
arrays = re.findall(r"^read_only global U8 (\w+)\[\] =\s*\{([^}]+)\};", source, re.M)
assert len(arrays) == 4
length = 0
for name, text in arrays:
    expected = bytes(int(x,16) for x in re.findall("0x([0-9a-fA-F]{2})",text))
    length += len(expected)
    matches = re.findall(r"^([a-f0-9]+) ([a-f0-9]+) ([DR]) "+name+r"$", log, re.M)
    assert len(matches) == 2, (name, matches)
    for (addr, size, kind), path in zip(matches,sys.argv[3:5]):
        off = int(addr,16)
        n = int(size,16)
        actual = Path(path).read_bytes()[off:off+n]
        assert actual == expected, (name,path,len(actual),len(expected))
    print(name,len(expected),hashlib.sha256(expected).hexdigest())
assert length == 1262016
print(length, "bytes match source and Clang")
