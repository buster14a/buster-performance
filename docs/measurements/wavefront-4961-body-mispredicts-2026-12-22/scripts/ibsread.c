// Reads perf.data of `perf record -R -e ibs_op/.../u` and counts, per instruction address of one mapping: op samples, retired
// branches, taken, mispredicted, and for mispredicted ones the summed dispatch-to-completion time.
// usage: ibsread perf.data MAPNAME > "addr ops branches taken misp lat"
#include <fcntl.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <linux/perf_event.h>
#include <unistd.h>

#define SLOTS (1u << 21)
typedef struct Row
{
    uint64_t addr;
    uint32_t ops, br, taken, misp;
    uint64_t lat;
} Row;

int main(int argc, char** argv)
{
    const int fd = open(argv[1], O_RDONLY);
    struct stat st;
    fstat(fd, &st);
    const uint8_t* const f = mmap(NULL, (size_t)st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
    uint64_t hdr[13];
    memcpy(hdr, f, sizeof hdr); // magic size attr_size attrs{off,size} data{off,size} ...
    struct perf_event_attr attr;
    memset(&attr, 0, sizeof attr);
    memcpy(&attr, f + hdr[3], hdr[2] - 16u < sizeof attr ? hdr[2] - 16u : sizeof attr);
    const uint64_t type = attr.sample_type;
    Row* const rows = calloc(SLOTS, sizeof(Row));
    uint64_t base = 0u, end = 0u, pgoff = 0u, samples = 0u, misp = 0u, outside = 0u;
    for (uint64_t o = hdr[5]; o < hdr[5] + hdr[6];)
    {
        struct perf_event_header h;
        memcpy(&h, f + o, sizeof h);
        const uint8_t* p = f + o + sizeof h;
        if (h.type == PERF_RECORD_MMAP2)
        {
            uint64_t a[3];
            uint32_t prot;
            memcpy(a, p + 8u, sizeof a);
            memcpy(&prot, p + 56u, 4u);
            const char* const name = (const char*)p + 64u;
            if ((prot & 4u) != 0u && strstr(name, argv[2]) != NULL)
            {
                base = a[0];
                end = a[0] + a[1];
                pgoff = a[2];
            }
        }
        else if (h.type == PERF_RECORD_SAMPLE)
        {
            if (type & PERF_SAMPLE_IDENTIFIER) { p += 8u; }
            if (type & PERF_SAMPLE_IP) { p += 8u; }
            if (type & PERF_SAMPLE_TID) { p += 8u; }
            if (type & PERF_SAMPLE_TIME) { p += 8u; }
            if (type & PERF_SAMPLE_ADDR) { p += 8u; }
            if (type & PERF_SAMPLE_ID) { p += 8u; }
            if (type & PERF_SAMPLE_STREAM_ID) { p += 8u; }
            if (type & PERF_SAMPLE_CPU) { p += 8u; }
            if (type & PERF_SAMPLE_PERIOD) { p += 8u; }
            if (type & PERF_SAMPLE_RAW)
            {
                uint64_t r[3];
                memcpy(r, p + 8u, sizeof r); // u32 size, u32 caps, then ctl, rip, data
                const uint64_t rip = r[1];
                const uint64_t d = r[2];
                samples += 1u;
                if (rip < base || rip >= end || ((d >> 38) & 1u) != 0u)
                {
                    outside += 1u;
                }
                else
                {
                    const uint64_t a = argc > 3 ? rip : rip - base + pgoff; // a third argument: the image is not position-independent
                    uint32_t s = (uint32_t)((a * UINT64_C(0x9E3779B97F4A7C15)) >> 43);
                    while (rows[s].addr != 0u && rows[s].addr != a) { s = (s + 1u) & (SLOTS - 1u); }
                    rows[s].addr = a;
                    rows[s].ops += 1u;
                    const uint32_t ret = (uint32_t)(d >> 37) & 1u; // BrnRet
                    rows[s].br += ret;
                    rows[s].taken += (uint32_t)(d >> 35) & 1u;
                    if (ret != 0u && ((d >> 36) & 1u) != 0u)
                    {
                        rows[s].misp += 1u;
                        rows[s].lat += ((d >> 16) & 0xffffu) - (d & 0xffffu);
                        misp += 1u;
                        if (getenv("MISSRAW") != NULL)
                        {
                            static FILE* f;
                            if (f == NULL) { f = fopen(getenv("MISSRAW"), "a"); }
                            fprintf(f, "%" PRIx64 " %u %u\n", a, (uint32_t)(((d >> 16) & 0xffffu) - (d & 0xffffu)), (uint32_t)(d & 0xffffu));
                        }
                    }
                }
            }
        }
        o += h.size;
        if (h.size == 0u) { break; }
    }
    fprintf(stderr, "sample_type %#" PRIx64 " samples %" PRIu64 " outside %" PRIu64 " mispredicted %" PRIu64 " base %#" PRIx64 " pgoff %#" PRIx64 "\n", type, samples, outside, misp, base, pgoff);
    for (uint32_t s = 0u; s < SLOTS; s += 1u)
    {
        if (rows[s].addr != 0u)
        {
            printf("%" PRIx64 " %u %u %u %u %" PRIu64 "\n", rows[s].addr, rows[s].ops, rows[s].br, rows[s].taken, rows[s].misp, rows[s].lat);
        }
    }
    return 0;
}
