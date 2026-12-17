// wfp_pack.c: Build a flat 64B-aligned, 256B-zero-padded .wfp source pack (#5284 census)
// Usage: wfp_pack <manifest.tsv> <out.wfp>
// Manifest format: <relpath>\t<abspath>[\t<extra>...]
#define _GNU_SOURCE
#include <errno.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define WFP_MAGIC "WFP1PACK"
#define WFP_VERSION 1u
#define WFP_SRC_PAD 256u

typedef struct WfpHeader
{
    char magic[8];
    uint32_t version;
    uint32_t entry_count;
    uint32_t ht_cap;
    uint32_t ht_mask;
    uint64_t ht_off;
    uint64_t strtab_off;
    uint64_t strtab_len;
    uint64_t payload_off;
    uint64_t total_bytes;
} WfpHeader;

typedef struct WfpSlot
{
    uint64_t hash;
    uint32_t name_off;
    uint32_t name_len;
    uint64_t data_off;
    uint32_t data_len;
    uint32_t flags;
    uint64_t dev;
    uint64_t ino;
} WfpSlot;

typedef struct PackItem
{
    char* relpath;
    char* abspath;
    uint64_t hash;
    uint32_t name_off;
    uint32_t name_len;
    uint64_t data_off;
    uint32_t data_len;
    uint64_t dev;
    uint64_t ino;
    uint8_t* data;
} PackItem;

static uint64_t fnv1a_64(const char* s, uint32_t len)
{
    uint64_t h = UINT64_C(14695981039346656037);
    for (uint32_t i = 0u; i < len; i += 1u)
    {
        h ^= (uint8_t)s[i];
        h *= UINT64_C(1099511628211);
    }
    return h == 0u ? 1u : h;
}

static uint64_t align64(uint64_t v)
{
    return (v + 63u) & ~UINT64_C(63);
}

static uint64_t now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * UINT64_C(1000000000) + (uint64_t)ts.tv_nsec;
}

static int write_all(int fd, const void* buf, size_t len)
{
    const uint8_t* p = (const uint8_t*)buf;
    size_t off = 0u;
    int rc = 0;
    while (off < len)
    {
        const ssize_t w = write(fd, p + off, len - off);
        if (w < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }
            rc = -1;
            break;
        }
        off += (size_t)w;
    }
    return rc;
}

int main(int argc, char** argv)
{
    if (argc != 3)
    {
        fprintf(stderr, "usage: %s <manifest.tsv> <out.wfp>\n", argv[0]);
        return 2;
    }
    const uint64_t t0 = now_ns();
    FILE* const mf = fopen(argv[1], "r");
    if (mf == NULL)
    {
        fprintf(stderr, "error: cannot open manifest %s: %s\n", argv[1], strerror(errno));
        return 1;
    }

    size_t cap = 1024u;
    size_t cnt = 0u;
    PackItem* items = (PackItem*)calloc(cap, sizeof(PackItem));
    if (items == NULL)
    {
        fclose(mf);
        return 1;
    }

    char line[4096];
    while (fgets(line, (int)sizeof(line), mf) != NULL)
    {
        size_t l = strlen(line);
        while (l > 0u && (line[l - 1u] == '\n' || line[l - 1u] == '\r'))
        {
            line[--l] = '\0';
        }
        if (l == 0u || line[0] == '#')
        {
            continue;
        }
        char* const tab = strchr(line, '\t');
        if (tab == NULL)
        {
            continue;
        }
        *tab = '\0';
        char* const rel = line;
        char* const abs_p = tab + 1;
        char* const tab2 = strchr(abs_p, '\t');
        if (tab2 != NULL)
        {
            *tab2 = '\0';
        }
        const uint32_t rlen = (uint32_t)strlen(rel);
        const uint64_t h = fnv1a_64(rel, rlen);
        int dup = 0;
        for (size_t i = 0u; i < cnt; i += 1u)
        {
            if (items[i].hash == h && items[i].name_len == rlen && memcmp(items[i].relpath, rel, rlen) == 0)
            {
                dup = 1;
                break;
            }
        }
        if (dup)
        {
            continue;
        }
        if (cnt == cap)
        {
            cap *= 2u;
            PackItem* const ni = (PackItem*)realloc(items, cap * sizeof(PackItem));
            if (ni == NULL)
            {
                fclose(mf);
                return 1;
            }
            items = ni;
        }
        struct stat st;
        const int fd = open(abs_p, O_RDONLY);
        if (fd < 0 || fstat(fd, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size < 0)
        {
            fprintf(stderr, "error: cannot stat/open %s: %s\n", abs_p, strerror(errno));
            if (fd >= 0)
            {
                close(fd);
            }
            fclose(mf);
            return 1;
        }
        const uint32_t fsz = (uint32_t)st.st_size;
        uint8_t* const data = (uint8_t*)malloc((size_t)fsz + 1u);
        if (data == NULL)
        {
            close(fd);
            fclose(mf);
            return 1;
        }
        uint32_t got = 0u;
        while (got < fsz)
        {
            const ssize_t r = read(fd, data + got, (size_t)(fsz - got));
            if (r <= 0)
            {
                break;
            }
            got += (uint32_t)r;
        }
        close(fd);
        if (got != fsz)
        {
            fprintf(stderr, "error: short read on %s (%u/%u)\n", abs_p, got, fsz);
            free(data);
            fclose(mf);
            return 1;
        }
        items[cnt].relpath = strdup(rel);
        items[cnt].abspath = strdup(abs_p);
        items[cnt].hash = h;
        items[cnt].name_len = rlen;
        items[cnt].data_len = fsz;
        items[cnt].dev = (uint64_t)st.st_dev;
        items[cnt].ino = (uint64_t)st.st_ino;
        items[cnt].data = data;
        cnt += 1u;
    }
    fclose(mf);

    uint32_t ht_cap = 64u;
    while (ht_cap < cnt * 2u + 16u)
    {
        ht_cap <<= 1u;
    }
    const uint32_t ht_mask = ht_cap - 1u;

    const uint64_t ht_off = align64(sizeof(WfpHeader));
    const uint64_t strtab_off = align64(ht_off + (uint64_t)ht_cap * sizeof(WfpSlot));

    uint64_t str_pos = 0u;
    for (size_t i = 0u; i < cnt; i += 1u)
    {
        items[i].name_off = (uint32_t)str_pos;
        str_pos += (uint64_t)items[i].name_len + 1u;
    }
    const uint64_t strtab_len = str_pos;
    const uint64_t payload_off = align64(strtab_off + strtab_len);

    uint64_t pay_pos = payload_off;
    uint64_t raw_bytes = 0u;
    for (size_t i = 0u; i < cnt; i += 1u)
    {
        pay_pos = align64(pay_pos);
        items[i].data_off = pay_pos;
        raw_bytes += (uint64_t)items[i].data_len;
        pay_pos += (uint64_t)items[i].data_len + WFP_SRC_PAD;
    }
    const uint64_t total_bytes = align64(pay_pos);

    uint8_t* const out = (uint8_t*)calloc(1u, (size_t)total_bytes);
    if (out == NULL)
    {
        fprintf(stderr, "error: oom allocating %llu bytes\n", (unsigned long long)total_bytes);
        return 1;
    }

    WfpHeader hdr;
    memset(&hdr, 0, sizeof(hdr));
    memcpy(hdr.magic, WFP_MAGIC, 8u);
    hdr.version = WFP_VERSION;
    hdr.entry_count = (uint32_t)cnt;
    hdr.ht_cap = ht_cap;
    hdr.ht_mask = ht_mask;
    hdr.ht_off = ht_off;
    hdr.strtab_off = strtab_off;
    hdr.strtab_len = strtab_len;
    hdr.payload_off = payload_off;
    hdr.total_bytes = total_bytes;
    memcpy(out, &hdr, sizeof(hdr));

    WfpSlot* const slots = (WfpSlot*)(out + ht_off);
    uint64_t byte_sum = 0u;
    for (size_t i = 0u; i < cnt; i += 1u)
    {
        memcpy(out + strtab_off + items[i].name_off, items[i].relpath, (size_t)items[i].name_len + 1u);
        if (items[i].data_len > 0u)
        {
            memcpy(out + items[i].data_off, items[i].data, (size_t)items[i].data_len);
            for (uint32_t b = 0u; b < items[i].data_len; b += 1u)
            {
                byte_sum += items[i].data[b];
            }
        }
        uint32_t s = (uint32_t)(items[i].hash & ht_mask);
        while (slots[s].hash != 0u)
        {
            s = (s + 1u) & ht_mask;
        }
        slots[s].hash = items[i].hash;
        slots[s].name_off = items[i].name_off;
        slots[s].name_len = items[i].name_len;
        slots[s].data_off = items[i].data_off;
        slots[s].data_len = items[i].data_len;
        slots[s].flags = 0u;
        slots[s].dev = items[i].dev;
        slots[s].ino = items[i].ino;
    }

    const int out_fd = open(argv[2], O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (out_fd < 0 || write_all(out_fd, out, (size_t)total_bytes) != 0)
    {
        fprintf(stderr, "error: cannot write %s: %s\n", argv[2], strerror(errno));
        if (out_fd >= 0)
        {
            close(out_fd);
        }
        free(out);
        return 1;
    }
    close(out_fd);
    free(out);

    const uint64_t t1 = now_ns();
    printf("entries=%zu raw_bytes=%llu wfp_bytes=%llu ht_cap=%u pack_us=%.1f byte_sum=%llu\n",
           cnt, (unsigned long long)raw_bytes, (unsigned long long)total_bytes,
           ht_cap, (double)(t1 - t0) / 1000.0, (unsigned long long)byte_sum);

    for (size_t i = 0u; i < cnt; i += 1u)
    {
        free(items[i].relpath);
        free(items[i].abspath);
        free(items[i].data);
    }
    free(items);
    return 0;
}
