import sys
kind=int(sys.argv[1])
p='src/buster/compiler/encode.c'; t=open(p).read()
fn='''// PLANTED SLOWDOWN for the sweep's test (kind %d): 1 arithmetic, 2 reads from main memory, 3 page faults. MOPS operations' share.
static char wf_plant_pages[32u << 20] __attribute__((aligned(4096)));
static void wf_plant(uint32_t mops, uint32_t units)
{
    static uint64_t owed;
    static uint64_t place;
#if %d == 1
    owed += (uint64_t)mops * 3u + units * 1300u; // eighths of an iteration of four cycles
    uint64_t x = place + owed;
    for (; owed >= 8u; owed -= 8u)
    {
        x = x * 0x9e3779b97f4a7c15u + 1u;
        __asm__("" : "+r"(x));
    }
    place = x;
#elif %d == 2
    owed += (uint64_t)mops + units * 420u;
    for (; owed >= 420u; owed -= 420u)
    {
        char* const line = wf_plant_pages + (place & 63u) * 64u;
        _mm_clflush(line);
        _mm_mfence();
        (void)*(volatile char*)line;
        _mm_lfence();
        place += 1u;
    }
#else
    owed += (uint64_t)mops + units * 900u;
    for (; owed >= 900u && place < sizeof(wf_plant_pages); owed -= 900u)
    {
        *(volatile char*)(wf_plant_pages + place) = 1;
        place += 4096u;
    }
#endif
}

'''%(kind,kind,kind)
a="static void wf_encode_flush(WfEngine* eng)\n{"; assert t.count(a)==1
i=t.index(a); i=t.rindex("\n\n",0,i)+2; t=t[:i]+fn+t[i:]
a="        eng->stats.total_mops += total;\n"; assert t.count(a)==1; t=t.replace(a,a+"        wf_plant(total, 0u);\n"); open(p,'w').write(t)
p='src/buster/compiler/unit.c'; t=open(p).read()
a="static bool wf_compile_unit_pooled_ex(WfEngine* eng, const char* path, bool timed, const WfPreCachedScan* pre)\n{\n"; assert t.count(a)==1
t=t.replace(a,a+"    wf_plant(0u, 1u);\n"); open(p,'w').write(t)
