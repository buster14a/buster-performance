# the vector layer's test looks for the compiler's sources by their old names in one flat directory
p='src/tests/isa.c'; t=open(p).read()
def sub(a,b):
    global t
    assert t.count(a)==1,(p,t.count(a),a[:100]); t=t.replace(a,b)
i=t.index("    // Scan all shipped compiler sources under src/buster/compiler/"); j=t.index("    // Scan shipped wavefront driver files",i)
t=t[:i]+'''    // Scan all sources of the compiler. Each of its directories has to have some, so that one that moves isn't left out.
    static const char* const directories[] = {
        "src/buster/compiler",
        "src/buster/compiler/cxx",
        "src/buster/compiler/opt",
        "src/buster/compiler/opt/x86_64",
    };
    for (size_t d = 0u; ok && d < sizeof(directories) / sizeof(directories[0]); d += 1u)
    {
        snprintf(path, sizeof(path), "%s/%s", repo, directories[d]);
        const uint32_t before = files_scanned;
        DIR* const dir = opendir(path);
        for (const struct dirent* de = dir != NULL ? readdir(dir) : NULL; de != NULL; de = readdir(dir))
        {
            const char* const fn = de->d_name;
            const size_t flen = strlen(fn);
            if (flen > 2u && (strcmp(fn + flen - 2u, ".c") == 0 || strcmp(fn + flen - 2u, ".h") == 0))
            {
                char fpath[4096];
                snprintf(fpath, sizeof(fpath), "%s/%s", path, fn);
                files_scanned += 1u;
                ok = wf_isa_audit_source_file(fpath, &missing) && ok;
            }
        }
        if (dir != NULL)
        {
            (void)closedir(dir);
        }
        if (files_scanned == before)
        {
            fprintf(stderr, "wf_host_isa_test: FAIL no sources in %s\\n", path);
            ok = false;
        }
    }

'''+t[j:]
open(p,'w').write(t); print("the vector layer's test: done")
# four of the drivers' files stand in those directories now
t=open(p).read()
for f in ('compiler/cli.c','compiler/opt/cli.c','compiler/opt/cli_record.c','compiler/cxx/print.c'): sub('        "src/buster/%s",\n'%f,'')
open(p,'w').write(t)
# and the engine's system layer stands beside the base
t=open(p).read()
i=t.index("    // Scan shipped wavefront driver files"); j=t.index("        \"src/buster/app/cc.c\",\n",i)
t=t[:i]+'    // Scan the drivers and the system layer.\n    static const char* const driver_files[] = {\n        "src/buster/os.h",\n'+t[j:]
open(p,'w').write(t)
