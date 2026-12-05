#!/usr/bin/env python3
"""Compare unseen application inputs and measure a missing static-runtime snapshot."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import time

root = Path(__file__).resolve().parent
head = (root / sys.argv[1]).resolve()
rows = {
    'override': ('#include <stdio.h>\nint puts(const char *s) { return s[0]; }\nint main(void) { return puts("B") == 66 ? 0 : 1; }\n', b''),
    'tls': ('#include <stdio.h>\n_Thread_local int counter = 36;\nint main(void) { printf("%d\\n", ++counter); return 0; }\n', b'37\n'),
    'sort': ('#include <stdio.h>\n#include <stdlib.h>\nstatic int cmp(const void *a, const void *b) { return *(const int *)a - *(const int *)b; }\nint main(void) { int v[] = {7, 2, 4}; qsort(v, 3, sizeof(int), cmp); printf("%d %d\\n", v[0], v[2]); return 0; }\n', b'2 7\n'),
}
with tempfile.TemporaryDirectory(prefix='buster-2546-new-') as name:
    scratch = Path(name)
    empty = scratch / 'prime.c'
    empty.write_text('int main(void) { return 73; }\n')
    binaries = {'base': root / 'base', 'head': head}
    for key in ('BUSTER_ARENA_POOL','BUSTER_HUGE_PAGES','BUSTER_EXIT_HELPER'):
        os.environ.pop(key, None)
    for mode in ('-static', '-static-pie'):
        cachepaths = {}
        for version, binary in binaries.items():
            cachepaths[version] = scratch / f'cache-{version}-{mode}'
            cachepaths[version].mkdir()
            subprocess.run([binary, mode, empty, '-o', scratch / 'prime'], check=True, env={**os.environ, 'XDG_CACHE_HOME': str(cachepaths[version])})
            assert subprocess.run([scratch / 'prime']).returncode == 73
        for label, (source, expected) in rows.items():
            fixture = scratch / f'{label}.c'
            fixture.write_text(source)
            outputs = []
            for version, binary in binaries.items():
                output = scratch / f'{label}-{version}'
                subprocess.run([binary, mode, fixture, '-o', output], check=True, env={**os.environ, 'XDG_CACHE_HOME': str(cachepaths[version])})
                assert subprocess.check_output([output]) == expected
                outputs.append(output.read_bytes())
            assert outputs[0] == outputs[1]
            print('match', mode, label, len(outputs[0]), hashlib.sha256(outputs[0]).hexdigest(), sep='\t', flush=True)
    print('cold_round\tversion\twall_ns\tsnapshot_bytes', flush=True)
    for round_number in range(15):
        versions = list(binaries) if round_number % 2 == 0 else list(reversed(binaries))
        for version in versions:
            with tempfile.TemporaryDirectory(dir=scratch) as fresh:
                start = time.monotonic_ns()
                subprocess.run([binaries[version], '-static', empty, '-o', scratch / f'cold-{version}'], check=True, env={**os.environ, 'XDG_CACHE_HOME': fresh})
                duration = time.monotonic_ns() - start
                snapshot = Path(fresh) / 'buster/runtime-static.snapshot'
                print(round_number + 1, version, duration, snapshot.stat().st_size, sep='\t', flush=True)
