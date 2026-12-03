import sys
from pathlib import Path
root=Path(sys.argv[1])
h=root/"shadow-headers"
h.mkdir(exist_ok=True)
(h/"shadow.h").write_text("unsigned physical(unsigned v) { return v+__LINE__; }\n")
same="shadow-headers/shadow.h"
s=f'#line 40 "{same}"\nunsigned earliest(unsigned v) {{ return v+__LINE__; }}\n'
s+=''.join(f'#line 1 "first-{i}.y"\n' for i in range(19))
s+=f'#include <shadow.h>\n#line 70 "{same}"\nunsigned before_growth(unsigned v) {{ return v+__LINE__; }}\n'
s+=''.join(f'#line 1 "another-{i}.y"\n' for i in range(70))
s+=f'#line 90 "{same}"\nunsigned after_growth(unsigned v) {{ return v+__LINE__; }}\n'
(root/"shadow.c").write_text(s)
for count in (65534,65535):
    s=''.join(f'#line 1 "f-{i:05d}.y"\n' for i in range(count))
    s+='#line 8 "f-00003.y"\nint endpoint(void) {return __LINE__;}\n'
    (root/f"limit-{count}.c").write_text(s)
