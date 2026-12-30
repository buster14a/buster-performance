// ibsa PERF.DATA > OUT: 32 bytes for each sampled micro-op that loads or stores: u32 ip, u16 tag to retire, u16 completion to retire, u64 data address,
// u32 op_data3 low, u16 miss latency, u16 tlb latency, u32 op_data2 low, u32 pid. Made from ibsx.c, whose op form it extends.
// op: u32 ip, u16 tag to retire, u16 completion to retire, u32 op_data >> 32, u32 op_data3 low, u16 miss latency, u16 tlb latency, u32 branch target
// fetch: u32 address, u16 latency, u16 0, u32 fetch control >> 32, u32 0, u64 extended control
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
static uint64_t r8(const unsigned char* p) { uint64_t v; memcpy(&v, p, 8); return v; }
static uint32_t r4(const unsigned char* p) { uint32_t v; memcpy(&v, p, 4); return v; }
int main(int c, char** v)
{
    if (c != 2) return 2;
    int fd = open(v[1], O_RDONLY); uint64_t all = 0; struct stat st; if (fd < 0 || fstat(fd, &st)) return 2;
    const unsigned char* b = mmap(0, st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
    uint64_t at_off = r8(b + 24), doff = r8(b + 40), dsize = r8(b + 48), type = r8(b + at_off + 24);
    uint64_t n = 0, kept = 0, lost = 0;
    if (type & (16 | 32)) { fprintf(stderr, "unexpected sample type %llx\n", (unsigned long long)type); return 1; }
    for (const unsigned char* p = b + doff; p < b + doff + dsize; p += *(const uint16_t*)(p + 6))
    {
        if (*(const uint16_t*)(p + 6) == 0) break;
        uint32_t t = r4(p); if (t == 2) lost += r8(p + 16); if (t != 9) continue;
        n++; const unsigned char* q = p + 8;
        static const uint32_t before[] = {1u << 16, 1, 2, 4, 8, 64, 512, 128, 256};
        for (int i = 0; i < 9; i++) if (type & before[i]) q += 8;
        uint32_t size = r4(q); q += 8; // size, caps
        unsigned char o[32]; memset(o, 0, 32); (void)size;
        // registers: op_ctl, op_rip, op_data, op_data2, op_data3, dc_linad, dc_physad, brtarget
        const uint64_t rip = r8(q + 8), d = r8(q + 16), d2 = r8(q + 24), d3 = r8(q + 32), la = r8(q + 40); if (rip >> 32) continue;
        all++; if (!(d3 & 3)) continue;
        const uint32_t ip = (uint32_t)rip, dl = (uint32_t)d3, d2l = (uint32_t)d2; const uint16_t cr = (uint16_t)d, tr = (uint16_t)(d >> 16), ml = (uint16_t)(d3 >> 32), tt = (uint16_t)(d3 >> 48);
        memcpy(o, &ip, 4); memcpy(o + 4, &tr, 2); memcpy(o + 6, &cr, 2); memcpy(o + 8, &la, 8); memcpy(o + 16, &dl, 4); memcpy(o + 20, &ml, 2); memcpy(o + 22, &tt, 2); memcpy(o + 24, &d2l, 4);
        fwrite(o, 32, 1, stdout); kept++;
    }
    fprintf(stderr, "%s: %llu samples in the program, %llu loads or stores, %llu lost, type %llx\n", v[1], (unsigned long long)all, (unsigned long long)kept, (unsigned long long)lost, (unsigned long long)type);
    return 0;
}
