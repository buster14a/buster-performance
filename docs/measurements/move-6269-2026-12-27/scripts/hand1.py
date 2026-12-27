# Hand edits on top of the tool's output: documents and settings. Each text has to stand there exactly once (or n times).
import os
R='/home/user/wt-mod2/'
def edit(p,subs):
    t=open(R+p).read()
    for s in subs:
        a,b=s[0],s[1]; n=s[2] if len(s)>2 else 1
        c=t.count(a)
        if c!=n: raise SystemExit('%s: expected %d, found %d: %r'%(p,n,c,a[:140]))
        t=t.replace(a,b)
    open(R+p,'w').write(t)
edit('.claude/skills/gate-9700x/SKILL.md',[('changes src/buster/compiler/c_wavefront*.c or its build flags','changes src/buster/compiler/ or its build flags')])
edit('.github/ISSUE_TEMPLATE/issue.md',[('`src/buster/compiler/c_wavefront*.c`)','`src/buster/compiler/`)')])
edit('.github/workflows/comparison-builds.yml',[('      - tools/wavefront/wf_bench*.c\n','      - src/buster/tools/dev/bench*.c\n')])
edit('AGENTS.md',[
 ('([#4961](https://github.com/buster14a/buster/issues/4961), `c_wavefront*.c`,\n','([#4961](https://github.com/buster14a/buster/issues/4961), `compiler/`,\n'),
 ('branch-free first, as the linker (`link.c`, `foreign*.c`) and the wavefront\ncompiler (`c_wavefront*.c`) are built.','branch-free first, as the linker (`linker/`) and the wavefront\ncompiler (`compiler/`) are built.'),
 ('Source entry points below are relative to `src/buster/compiler/`, except\n`tools/` paths; each guide has the details.','Source entry points below are relative to `src/buster/`, those of tests to\n`src/`; each guide has the details.'),
 ('— `cxx_*.c`, `tools/wavefront/` — [guide](docs/commands/cxx.md).','— `compiler/cxx/`, `tests/compiler/cxx/` — [guide](docs/commands/cxx.md).'),
 ('wf_bench, wf_memtrace, wf_t3_trips` — `tools/wavefront/` — [guide](docs/commands/wavefront.md).','wf_bench, wf_memtrace, wf_t3_trips` — `compiler/`, `tests/compiler/`, `tools/dev/` — [guide](docs/commands/wavefront.md).'),
])
edit('CONTRIBUTING.md',[('`c_wavefront*.c`); report','`src/buster/compiler/`); report'),('`foreign*.c` linker','`src/buster/linker/` linker')])
edit('README.md',[('`src/buster/compiler/c_wavefront*.c` and `tools/wavefront/`','`src/buster/compiler/` and `src/tests/compiler/`')])
edit('THIRD_PARTY_NOTICES.md',[
 ('| `src/buster/compiler/cxx*.[ch]`, `tools/wavefront/wf_cxx*.c`, `src/samples/compiler/cxx/`','| `src/buster/compiler/cxx/`, `src/buster/app/cxx.c`, `src/tests/compiler/cxx/`, `src/samples/compiler/cxx/`'),
])
edit('docs/coding-style.md',[('`foreign*.c`) are built.','`linker/`) are built.')])
edit('docs/commands/README.md',[
 ('Source entry points below are relative\nto `src/buster/compiler/`, except paths beginning with `tools/`. A guide also\n','Source entry points below are relative\nto `src/buster/`, those of tests to `src/`. A guide also\n'),
 ('| `compiler/unit.c`, `tools/wavefront/` | [wavefront]','| `compiler/unit.c`, `tests/compiler/gates.c`, `tools/dev/` | [wavefront]'),
 ('| `compiler/cxx/state.h`, `cxx_*.c`, `tools/wavefront/` | [cxx]','| `compiler/cxx/`, `tests/compiler/cxx/check.c` | [cxx]'),
])
edit('docs/commands/foreign-driver.md',[('(`foreign_driver*_test.c`,','(`tests/linker/driver*.c`,')])
edit('docs/commands/wavefront-language.md',[('`c_wavefront_{base.h,lex.c,intern.c,pp.c,c17_cold.c,lower.c,encode.c}`','`src/buster/compiler/{engine.h,lex.c,intern.c,pp.c,lower_c17.c,lower.c,encode.c}`')])
edit('docs/commands/wavefront-optimizer.md',[('(`src/buster/compiler/c_wavefront_opt_ir.{h,c}`, #5601)','(`src/buster/compiler/opt/ir.{h,c}`, #5601)')])
edit('docs/commands/wavefront.md',[('(`src/buster/compiler/c_wavefront*.c`)','(`src/buster/compiler/`)')])
edit('docs/correctness-architecture.md',[('(a C file in `tools/wavefront/`)','(a C file in `src/tests/compiler/`)'),('Written in C under `tools/wavefront/`:','Written in C under `src/tests/compiler/`:')])
edit('docs/hosted-coverage.md',[('(`link.c`, `link_program.c`, `foreign*.c`, `executable*.c`)','(`src/buster/linker/`)'),('(`c_wavefront*.c`, `tools/wavefront/`)','(`src/buster/compiler/`, `src/tests/compiler/`)')])
edit('docs/object-writer-and-linker.md',[("executable was then the foreign objects' link of its objects (`foreign*.c`, the","executable was then the foreign objects' link of its objects (`linker/*.c`, the")])
edit('docs/wavefront-debug-info.md',[('New code goes in `c_wavefront_debug.c`,','New code goes in `debug.c` in `compiler/`,')])
edit('docs/wavefront-vectors.md',[('by file (`c_wavefront_opt_...`):','by file (`compiler/opt/...`):')])
print('documents: done')
