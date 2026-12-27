# Which part a file goes to comes from the hash of its path. The new paths put several heavy files into one part, so an edit's build waited longer, by the clock alone. A
# number mixed into the hash deals them anew
R='/home/user/wt-mod2/'
def edit(p,subs):
    t=open(R+p).read()
    for a,b in subs:
        c=t.count(a)
        if c!=1: raise SystemExit('%s: %d of %r'%(p,c,a[:160]))
        t=t.replace(a,b)
    open(R+p,'w').write(t)
edit('src/buster/tools/codegen/presplit.c',[
('''[--cohere CAP] [--spread S] [--tests-optnone]
''','''[--cohere CAP] [--spread S] [--deal N] [--tests-optnone]
'''),
('''    uint64_t cohere;
    uint64_t spread;
''','''    uint64_t cohere;
    uint64_t spread;
    // Mixed into each file's hash, which says where its run of parts begins; 0 leaves the hash as it is.
    uint64_t deal;
'''),
('''        const PresplitFile* source = &plan->files[file];
        entry->part = (uint32_t)(((source->hash >> 20) % plan->parts + slice % source->run) % plan->parts);
''','''        const PresplitFile* source = &plan->files[file];
        const uint64_t dealt = plan->deal == 0 ? source->hash : presplit_mix(source->hash, plan->deal);
        entry->part = (uint32_t)(((dealt >> 20) % plan->parts + slice % source->run) % plan->parts);
'''),
('''strcmp(argv[i], "--spread") == 0 || strcmp(argv[i], "--copy-limit") == 0) && i + 1 < argc)''','''strcmp(argv[i], "--spread") == 0 || strcmp(argv[i], "--deal") == 0 || strcmp(argv[i], "--copy-limit") == 0) && i + 1 < argc)'''),
('''                valid = valid && value != 0 && value <= BUSTER_PRESPLIT_MAXIMUM_PARTS;
            }
''','''                valid = valid && value != 0 && value <= BUSTER_PRESPLIT_MAXIMUM_PARTS;
            }
            else if (strcmp(argv[i], "--deal") == 0)
            {
                plan->deal = value;
            }
'''),
('''[--cohere CAP] [--spread S] [--tests-optnone] [--strip-debug]''','''[--cohere CAP] [--spread S] [--deal N] [--tests-optnone] [--strip-debug]'''),
])
edit('cmake/BusterCodegen.cmake',[
('''# edit, with the tests' functions optnone.
''','''# edit, with the tests' functions optnone. A file's parts follow from the hash of its path, so files that move are dealt
# anew, and by bad luck the heavy ones share a part, which every edit's build then waits for. --deal is a number mixed
# into that hash: 90, one of the most even of 240, since the paths of #6269's move. A later move looks for another one.
'''),
('''set(BUSTER_DEVELOP_SPLIT_OPTIONS --import 100 --anchor 24 --cohere 150000 --spread 2 --tests-optnone)''','''set(BUSTER_DEVELOP_SPLIT_OPTIONS --import 100 --anchor 24 --cohere 150000 --spread 2 --deal 90 --tests-optnone)'''),
])
edit('docs/commands/build.md',[
("""- **DWARF 4 line tables** (`-gdwarf-4 -gline-tables-only`, whatever
  `BUSTER_DEBUG_INFO` says), which record no file's checksum, so that an edit
  of a file recompiles only the parts its edit changed.
""","""- **DWARF 4 line tables** (`-gdwarf-4 -gline-tables-only`, whatever
  `BUSTER_DEBUG_INFO` says), which record no file's checksum, so that an edit
  of a file recompiles only the parts its edit changed.
- **The heavy files are apart** (`--deal 90`). The hash of a file's path says
  which part its functions begin in, so a move deals the files anew. After
  #6269's, by bad luck, an edit of the linker waited 5.2 s instead of 3.9 s for
  one large part. `--deal` is a number mixed into that hash. After a move, time
  the edits (`wf_bench --build-times`), and if they are slower, try other
  numbers: `presplit --report` prints each part's cost.
""")])
