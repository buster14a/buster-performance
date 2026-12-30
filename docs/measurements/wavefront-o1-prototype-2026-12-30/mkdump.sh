#!/bin/bash
# mkdump.sh TREE OUT: buster-opt of TREE that also writes the text of each function's IR behind B1 to descriptor 9, if that is open.
set -u; tree=$1; out=$2; mkdir -p $out/inc/buster/compiler/opt $out/inc/app; cd "$tree" || exit 1
python3 - "$tree" "$out" <<'P'
import sys
t,o=sys.argv[1:3]
s=open(t+'/src/buster/compiler/opt/codegen.c').read()
a='    const bool built = !eng->failed && cg->mod.func_count == funcs + 1u;\n'
assert s.count(a)==1
hook='''    if (built)
    {
        static char wf_dump_text[256u << 20];
        size_t wf_dump_len = 0u;
        if (wf_opt_print_func_ir(&cg->mod, funcs, wf_dump_text, sizeof(wf_dump_text), &wf_dump_len))
        {
            size_t at = 0u;
            while (at < wf_dump_len)
            {
                const ssize_t w = write(9, wf_dump_text + at, wf_dump_len - at);
                if (w <= 0)
                {
                    break;
                }
                at += (size_t)w;
            }
        }
    }
'''
s=s.replace(a,a+hook)
open(o+'/inc/buster/compiler/opt/codegen.c','w').write('#include <unistd.h>\n#include <buster/compiler/opt/ir_text.c>\n'+s)
s=open(t+'/src/buster/app/opt.c').read()
s=s.replace('#include "cc_start.c"','static int wf_cc_main(int argc, char** argv);')
s=s.replace('__wrap___register_frame_info','wf_dump_unused_a').replace('__wrap___deregister_frame_info','wf_dump_unused_b')
s+='\nint main(int argc, char** argv) { return wf_cc_main(argc, argv); }\n'
open(o+'/inc/app/opt.c','w').write(s)
P
mapfile -d '' -t f < <(BUSTER_HOST_ARCH=vector ./build.sh print-host-flags)
clang "${f[@]}" ${DUMP_FLAGS:-} ${DUMP_OPT:--O1} -fno-strict-aliasing -fsigned-char -ffp-contract=off -fno-pie -w -I$out/inc -Isrc -Isrc/buster/app $out/inc/app/opt.c -o $out/buster-opt -no-pie -lm 2>&1 | grep -E "error|undefined" | head -20
ls -la $out/buster-opt
