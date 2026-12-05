"""Cross-check the static driver's output with ordered atoms, named sections and zero-fill geometry."""
import hashlib
import os
from pathlib import Path
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parent
fixtures = {
    'priorities': """
static int order;
__attribute__((constructor(211))) static void later(void) { order = order * 10 + 2; }
__attribute__((constructor(101))) static void earlier(void) { order = order * 10 + 1; }
int main(void) { return order != 12; }
""",
    'aligned': """
#include <stdint.h>
static volatile int x __attribute__((aligned(4096))) = 17;
static volatile unsigned char y[8193] __attribute__((aligned(1024)));
int main(void) {
    y[8192] = 4;
    return ((uintptr_t)&x % 4096) || ((uintptr_t)y % 1024) || x + y[8192] != 21;
}
""",
    'section-bounds': """
__attribute__((section("mysec"))) int data_in_section = 5;
extern int __start_mysec[], __stop_mysec[];
int main(void) { return data_in_section != 5 || __stop_mysec - __start_mysec != 1; }
""",
    'large-bss': """
volatile unsigned char large[0x80000010UL];
int main(void) { large[0] = 5; return large[0] != 5; }
""",
}
with tempfile.TemporaryDirectory() as work:
    place = Path(work)
    primer = place/'primer.c'
    primer.write_text('int main(void) { return 73; }\n')
    compilers = [root/'base', root/sys.argv[1]]
    for opt in ('-static','-static-pie'):
        for i,compiler in enumerate(compilers):
            cache = place/f'cache-{i}'
            cache.mkdir(exist_ok=True)
            env=dict(os.environ,XDG_CACHE_HOME=str(cache),LC_ALL='C')
            subprocess.run([compiler,opt,primer,'-o',place/'primer'],env=env,check=True)
            assert subprocess.run([place/'primer']).returncode == 73
            for name,source in fixtures.items():
                path=place/(name+'.c')
                path.write_text(source)
                elf=place/f'{name}-{i}'
                subprocess.run([compiler,opt,path,'-o',elf],env=env,check=True)
                subprocess.run([elf],check=True,timeout=5)
                if i==1:
                    content=elf.read_bytes()
                    assert content==(place/f'{name}-0').read_bytes(),(opt,name)
                    print(opt,name,len(content),hashlib.sha256(content).hexdigest(),sep='\t',flush=True)
