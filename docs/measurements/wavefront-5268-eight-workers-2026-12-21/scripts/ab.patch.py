import sys
path = sys.argv[1]
text = open(path).read()
old = """        (void)mmap(eng->src_arena, eng->src_mapped_len, PROT_READ | PROT_WRITE,
                   MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED | MAP_NORESERVE, -1, 0);
        eng->src_mapped_len = 0u;
"""
new = """        (void)mmap(eng->src_arena, eng->src_mapped_len, PROT_READ | PROT_WRITE,
                   MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED | MAP_NORESERVE, -1, 0);
        static int wf_ab_nohuge = -1;
        if (wf_ab_nohuge < 0)
        {
            wf_ab_nohuge = getenv("BUSTER_WF_AB_NOHUGE") != NULL;
        }
        if (wf_ab_nohuge != 0)
        {
            (void)madvise(eng->src_arena, eng->src_mapped_len, MADV_NOHUGEPAGE);
        }
        eng->src_mapped_len = 0u;
"""
assert text.count(old) == 1
open(path, "w").write(text.replace(old, new))
