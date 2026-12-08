import struct
import sys

for path in sys.argv[1:]:
    v = struct.unpack('<64Q', open(path, 'rb').read()[:512])
    fallback, common = v[40], v[41]
    print(f'{path}: fallback sections {fallback} of {fallback + common}, common {common}; '
          f'batches by vector {v[24]} ({v[26]} relocations), one at a time {v[25]} ({v[27]})')
