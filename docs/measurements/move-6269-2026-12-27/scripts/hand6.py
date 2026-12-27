# Hand edits, part 6: the guide, the settings for clangd and Git, CI's check for old places, the design documents
import os
R='/home/user/wt-mod2/'
def edit(p,subs):
    t=open(R+p).read()
    for s in subs:
        a,b=s[0],s[1]; n=s[2] if len(s)>2 else 1
        c=t.count(a)
        if c!=n: raise SystemExit('%s: expected %d, found %d: %r'%(p,n,c,a[:160]))
        t=t.replace(a,b)
    open(R+p,'w').write(t)
def new(p,t):
    if os.path.exists(R+p): raise SystemExit(p+' exists')
    open(R+p,'w').write(t)
new('docs/commands/restructure.md','''# restructure

In Mod 2 of [#6269](https://github.com/buster14a/buster/issues/6269) the repository's files, directories and programs got
new places and names ([the layout](../structure.md#layout-and-modules)). `src/buster/tools/ci/restructure.c` did that from
a map beside it, `restructure.map`. It also brings a branch from before the move over it, and refuses a new file in an old
place.

Run commands from the repository root. Follow the [shared agent rules](../../AGENTS.md). [Command index](README.md).

## A branch from before the move

Don't use `git merge` for this one merge. `main` was also changed by hand, so you would get conflicts in places that you
never touched. Commit your changes, and then:

```sh
git fetch origin main
git show origin/main:src/buster/tools/ci/restructure.c > build/restructure.c
clang -O2 -o build/restructure build/restructure.c
build/restructure merge origin/main
```

- **The result is an ordinary merge commit** of your branch and `main`, with your files in their new places. After it,
  `git merge` works as ever.
- **It moves your branch and the commit that it started from,** each by itself, and merges with these two. So only what you
  changed meets what `main` changed.
- **A conflict that is left is a real one.** Resolve it, `git add` the file, and `git commit`. `git merge --abort` takes the
  whole merge back.
- **It prints what the map can't decide:** a new file of yours without a place, and each mention that your branch brings of
  a directory whose files went to several, such as `tools/wavefront/`. Those are yours to correct.
- **It loses nothing of yours.** If anything that Git doesn't know or ignores stands at a new place, or if a directory above a
  file is a link, it names that and changes nothing.
- **Your samples keep every byte.** An old name in one can be what it tests, so the tool only names each new sample that has
  any. Correct it by hand if it should follow the move. The exceptions are the 44 samples that the map names with `edit`:
  they follow the move as a whole, with what your branch has put into them.

If you have used `git merge` already, files of yours can be left in old places, and CI's policy job names each with its new
place. `build/restructure apply` moves them and their mentions. It refuses in the same cases as `merge`.

## The map

The first lines of `restructure.c` have its format: where files go, by exact paths and patterns, what a directory is called
in texts, the programs' names, the files that keep old names on purpose, and the samples that follow the move.

- **A new file in an old place fails** in CI (`restructure check`), with the place where it belongs.
- **A path in a comment or a guide** can leave out `src/buster/` or `src/`, as in `linker/gc.c` and `tests/lane.c`. The
  [style check](ci.md) finds out whether it exists.
- **A tool that builds old and new revisions** takes the places in either from `src/buster/tools/dev/revisions.h`.

## The move can be repeated

The commit of the move has nothing but the tool's output. In the commit before it, the tool and the map are in `tools/ci/`,
and there this gives the move's own tree, byte for byte:

```sh
clang -O2 -o build/restructure tools/ci/restructure.c && build/restructure apply
```

What had to be changed by hand is in the commits after it.

## Tests

```sh
build/restructure --self-test
```

It moves small repositories with one of each case, twice, and merges a branch without a conflict and one with one. CI runs it
in the policy job.
''')
new('.clangd','''# Samples are data, and some of them are invalid C on purpose (docs/structure.md): no diagnostics for them, and no index.
If:
  PathMatch: src/samples/.*
Diagnostics:
  Suppress: '*'
Index:
  Background: Skip
''')
new('.gitattributes','''# A sample is data whose bytes count, its line ends too, so Git converts none of them on any system (docs/structure.md).
/src/samples/** -text
''')
edit('.github/workflows/9700x.yml',[
 ('''      # The coding style's one return per function, at the end (#5182): every tracked C source and header under src/
      # and tools/, against the allowlist of the functions that broke it when the check began, which only shrinks.
''','''      # The coding style's one return per function, at the end (#5182): every tracked C source and header under src/ but
      # the samples and the programs that test CI's tools.
'''),
 ('''      # declaration, tabs, goto and macro names in every tracked C source and header under src/ and tools/, and the
''','''      # declaration, tabs, goto and macro names in the same C sources and headers, and the
'''),
 ('''      # Every test, gate and check has an entry in src/tests/inventory.txt,''','''      # Files and programs got new places and names in Mod 2 of #6269. A file that a branch from before it brings to an old
      # place fails here, with its new one (docs/commands/restructure.md).
      - name: Refuse files in the places that the move left
        if: ${{ !cancelled() }}
        shell: bash
        run: |
          set -euo pipefail
          clang -std=c17 -O2 -Wall -Wextra -Werror -o "$RUNNER_TEMP/restructure" src/buster/tools/ci/restructure.c
          "$RUNNER_TEMP/restructure" --self-test
          "$RUNNER_TEMP/restructure" check

      # Every test, gate and check has an entry in src/tests/inventory.txt,'''),
])
edit('src/tests/inventory.txt',[('''rules/sign-offs
''','''rules/old-places
  proves   No file stands in a place that the move of #6269 has left, and a branch from before it can be merged
  owner    ci
  today    9700x.yml policy: Refuse files in the places that the move left

rules/sign-offs
''')])
edit('AGENTS.md',[
 ('harnesses live in `tools/` here);','harnesses live in `src/buster/tools/dev/` here);'),
 ('regression programs under `tests/` as runtime data;','regression programs under `src/samples/` as runtime data;'),
 ('''- `build/compiler COMMAND`, `buster-ld`'s response files''','''- `restructure merge COMMIT` (a branch from before the files moved, #6269), `check` —
  `src/buster/tools/ci/restructure.c` — [guide](docs/commands/restructure.md).
- `build/compiler COMMAND`, `buster-ld`'s response files''')])
edit('CONTRIBUTING.md',[('harnesses (under `tools/`),','harnesses (under `src/buster/tools/dev/`),')])
edit('README.md',[('(under `tools/`), design','(under `src/buster/tools/dev/`), design')])
edit('docs/coding-style.md',[('Test\n  fixture headers under `tests/` that','Test\n  fixture headers under `src/samples/` that')])
edit('docs/commands/build.md',[
 ('expected outputs and case list live under `tests/`, which','expected outputs and case list live under `src/samples/`, which'),
 ('Nothing under `tests/` is a build input:','Nothing under `src/samples/` is a build input:'),
 ('Any `tests/` path in those','Any `src/samples/` path in those'),
])
edit('THIRD_PARTY_NOTICES.md',[('`tests/sanitizers/`, `src/tests/fuzz.c`, `tests/fuzz/` and','`src/samples/tools/ci/sanitizers/`, `src/tests/lane_resources.c`, `src/tests/fuzz.c`, `src/tests/fuzz_entry_override.c`, `src/tests/fuzz_entry_probe.c` and')])
edit('src/buster/tools/ci/style.c',[('// and headers under src/ and tools/ are lexed once each','// and headers under src/ (style_scan_file has the exceptions) are lexed once each')])
edit('docs/commands/README.md',[('''| `build/compiler COMMAND`, the usage message,''','''| `restructure merge, check` (a branch from before the files moved) | `src/buster/tools/ci/restructure.c`, `src/buster/tools/ci/restructure.map` | [restructure](restructure.md) |
| `build/compiler COMMAND`, the usage message,''')])
edit('docs/structure.md',[
 ('    compiler/     lex pp intern lower encode number ...   today c_wavefront_*\n','    compiler/     lex pp intern lower encode number ...   c_wavefront_* until Mod 2\n'),
 ('      opt/        ir b1 b2 ... and x86_64/ aarch64/       today c_wavefront_opt_*\n','      opt/        ir b1 b2 ... and x86_64/ aarch64/       c_wavefront_opt_* until Mod 2\n'),
 ('''| Program today | After the move |
| --- | --- |
| `buster-cc`, `buster-opt`, `buster-cxx` | `buster-cc`, `buster-opt`, `buster-cxx` |
| `buster-ld`, `buster-ldc` | the same |
| `build/compiler`, `buster-wf` | gone. Their commands go to the test programs, the runner and `buster-dev` |
''','''| Program | |
| --- | --- |
| `buster-cc`, `buster-opt`, `buster-cxx` | `buster-wf-cc`, `buster-wf-opt` and `buster-wf-cxx` until Mod 2 |
| `buster-ld`, `buster-ldc` | keep their names |
| `build/compiler`, `buster-wf` | go. Their commands go to the test programs, the runner and `buster-dev` |
'''),
 ('''- **Reuse, don't rewrite.** `os.h` is `os.h`, `cpu.h` is `cpu.h`, `isa.h` is `isa.h`. Arena,
  lane and exit helper come out of `lane.c`.''','''- **Reuse, don't rewrite.** `os.h` was `c_wavefront_sys.h`, `cpu.h` was `host_tier.h`, and `isa.h` was `host_isa.h`.
  Arena, lane and exit helper come out of `lane.c`.'''),
 ('''**How files move.** A tool, `restructure.c` in `src/buster/tools/ci/`, applies a committed map from old to new,
`restructure.map`, to a checkout. It runs again on the newest `main` just before a merge. An open branch runs it on
itself and then merges `main`. In Mod 3''','''**How files move.** [`restructure`](commands/restructure.md) applies a committed map from old to new to a checkout. It runs
again on the newest `main` just before a merge, and it merges `main` into an open branch from before the move. In Mod 3'''),
])
edit('docs/hosts.md',[('''- **`os.h` is the only way to the system.** `os.h` already is that for the compiler, with 26 calls. Its
''','''- **`os.h` is the only way to the system.** For the compiler it already is, with 26 calls. Its
''')])
edit('src/samples/compiler/objcheck/shapes.c',[('''so that each of its seeded faults (tools/wavefront/
// wf_objcheck_faults.c) has a place''','''so that each of its seeded faults (src/tests/
// compiler/objcheck_faults.c) has a place''')])
edit('src/buster/tools/ci/restructure.map',[('''# Both are about the old names.
keep src/buster/tools/ci/restructure.c
keep src/buster/tools/ci/restructure.map
''','''# These name old places on purpose, so a second run leaves them alone: the move's own tool and guide, what builds revisions from
# before it, and documents that say what a file was called.
keep docs/commands/restructure.md
keep docs/structure.md
keep src/buster/tools/ci/build-benchmarks.c
keep src/buster/tools/ci/campaign-worker.c
keep src/buster/tools/ci/nightly-worker.c
keep src/buster/tools/ci/restructure.c
keep src/buster/tools/ci/restructure.map
keep src/buster/tools/dev/bench_times.c
keep src/buster/tools/dev/driver_flags.h
keep src/buster/tools/dev/revisions.h
keep src/tests/tools/ci/build-benchmarks-fixtures.c
''')])
if os.path.exists(R+'exec.txt'): os.remove(R+'exec.txt')
print('documents and settings: done')
