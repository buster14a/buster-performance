// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Census of buster's inflate.c on the zlib-compressed debug sections of ELF objects (2026-12-21).
//
//   census [--rounds N] [--no-time] --group NAME FILE.o... [--group NAME FILE.o...]...
//
// For each group of objects it takes every SHF_COMPRESSED section of type ELFCOMPRESS_ZLIB and prints
//   - what the streams are: sections by name, blocks by type, literals, matches, their lengths, distances and code
//     lengths, runs of literals, the steps inflate.c's fast loop takes and the table lookups two table designs need
//     (counted by this file's own decoder, a full 15-bit table a code, checked byte for byte against both decoders);
//   - what decoding costs: user cycles, instructions, branches and branch misses (one perf_event_open group) and wall
//     nanoseconds of inflate.c's inflate_zlib and of the system zlib's uncompress, by the size of a stream's output,
//     the median of the rounds, the decoders taking turns over warm, written output buffers;
//   - inflate.c's parts alone: its Adler-32 over the outputs, and its three table builds of every dynamic block.
// Build: see run.sh. inflate.c is included as the linker's unity units include it.
#define _GNU_SOURCE
#include <elf.h>
#include <fcntl.h>
#include <immintrin.h>
#include <inttypes.h>
#include <linux/perf_event.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>
#include <zlib.h>

#include <buster/compiler/inflate.c>

#define CLASSES 4
#define KINDS 10
#define ROUNDS_MAX 64

static const char* const class_names[CLASSES] = { "under-4K", "4K-64K", "64K-1M", "1M-up" };
static const char* const kind_names[KINDS] = { ".debug_info",        ".debug_str",      ".debug_line",     ".debug_abbrev", ".debug_loclists",
                                               ".debug_rnglists",    ".debug_addr",     ".debug_str_offsets", ".debug_line_str", "other" };

typedef struct Stream Stream;
struct Stream
{
    const uint8_t* in;
    uint64_t in_length;
    uint64_t size;
    uint8_t* out;
    uint8_t* expect;
    uint32_t kind;
    uint32_t class;
};

typedef struct Header Header;
struct Header
{
    uint8_t ordered[19];
    uint8_t lengths[286 + 30];
    uint16_t literal_count;
    uint16_t distance_count;
};

typedef struct Census Census;
struct Census
{
    uint64_t streams, in_bytes, out_bytes;
    uint64_t kind_streams[KINDS], kind_in[KINDS], kind_out[KINDS];
    uint64_t class_streams[CLASSES], class_in[CLASSES], class_out[CLASSES];
    uint64_t blocks[3], stored_bytes;
    uint64_t literals, matches, match_bytes, ends;
    uint64_t length_hist[7];   // 3, 4, 5-8, 9-16, 17-32, 33-64, 65-258
    uint64_t distance_hist[4]; // 1-7, 8-15, 16-32767, 32768
    uint64_t run_hist[7];      // literals before a match or a block's end: 0, 1, 2, 3, 4-7, 8-15, 16 or more
    uint64_t literal_bits, match_bits;
    uint64_t literal_long, length_long, distance_long; // codes of more than 11 bits (inflate.c's table)
    uint64_t steps;                                    // inflate.c's fast loop: a run of r literals and what ends it take r / 3 + 1
    uint64_t split_long, split_long64, split_codes, split_close, split_near, codes13;
    uint64_t back_hist[6];
    uint64_t pairs, singles, whole, split;             // a 12-bit table whose entry is two literals or a short match
};

typedef struct Full Full;
struct Full
{
    uint16_t table[1u << 15]; // symbol << 4 | length; 0 where no code starts
};

typedef struct Reader Reader;
struct Reader
{
    const uint8_t* next;
    const uint8_t* end;
    uint64_t bits;
    uint32_t count;
};

static Header* headers;
static uint64_t header_count, header_capacity;

static void die(const char* what, const char* name)
{
    fprintf(stderr, "census: %s: %s\n", what, name);
    exit(1);
}

static void fill(Reader* r)
{
    while (r->count <= 56 && r->next < r->end)
    {
        r->bits |= (uint64_t)*r->next++ << r->count;
        r->count += 8;
    }
}

static uint32_t take(Reader* r, uint32_t n)
{
    fill(r);
    if (r->count < n)
    {
        die("truncated stream", "reader");
    }
    const uint32_t value = (uint32_t)(r->bits & ((1ull << n) - 1));
    r->bits >>= n;
    r->count -= n;
    return value;
}

static void full_build(Full* f, const uint8_t* lengths, uint32_t count)
{
    uint32_t counts[16] = { 0 };
    uint32_t next[16] = { 0 };
    memset(f->table, 0, sizeof(f->table));
    for (uint32_t i = 0; i < count; i += 1)
    {
        counts[lengths[i]] += 1;
    }
    counts[0] = 0;
    uint32_t code = 0;
    for (uint32_t length = 1; length <= 15; length += 1)
    {
        code = (code + counts[length - 1]) << 1;
        next[length] = code;
    }
    for (uint32_t i = 0; i < count; i += 1)
    {
        const uint32_t length = lengths[i];
        if (length != 0)
        {
            const uint32_t value = next[length]++;
            uint32_t reversed = 0;
            for (uint32_t bit = 0; bit < length; bit += 1)
            {
                reversed |= ((value >> bit) & 1) << (length - 1 - bit);
            }
            for (uint32_t at = reversed; at < (1u << 15); at += 1u << length)
            {
                f->table[at] = (uint16_t)(i << 4 | length);
            }
        }
    }
}

static uint32_t full_decode(Reader* r, const Full* f, uint32_t* length)
{
    fill(r);
    const uint16_t entry = f->table[r->bits & 0x7fff];
    const uint32_t bits = entry & 15;
    if (entry == 0 || bits > r->count)
    {
        die("no code", "reader");
    }
    r->bits >>= bits;
    r->count -= bits;
    *length = bits;
    return entry >> 4;
}

// The pending literal of the two-literal table's model: its code's bits, or 0 for none.
static void model_flush(Census* c, uint32_t* pending)
{
    if (*pending != 0)
    {
        c->singles += 1;
        *pending = 0;
    }
}

static void census_symbols(Census* c, Reader* r, const Full* literals, const Full* distances, uint8_t* out, uint64_t size, uint64_t* at)
{
    uint32_t run = 0;
    uint32_t pending = 0;
    bool ended = false;
    while (!ended)
    {
        uint32_t bits = 0;
        const uint32_t symbol = full_decode(r, literals, &bits);
        if (symbol < 256)
        {
            if (*at >= size)
            {
                die("output overrun", "literal");
            }
            out[(*at)++] = (uint8_t)symbol;
            c->literals += 1;
            c->literal_bits += bits;
            c->literal_long += bits > 11;
            run += 1;
            if (pending != 0 && pending + bits <= 12)
            {
                c->pairs += 1;
                pending = 0;
            }
            else
            {
                model_flush(c, &pending);
                pending = bits;
            }
        }
        else
        {
            c->run_hist[run < 4 ? run : run < 8 ? 4 : run < 16 ? 5 : 6] += 1;
            c->steps += run / 3 + 1;
            run = 0;
            model_flush(c, &pending);
            if (symbol == 256)
            {
                c->ends += 1;
                ended = true;
            }
            else
            {
                if (symbol - 257 >= 29)
                {
                    die("bad length symbol", "match");
                }
                const uint32_t length_extra = inflate_length_extra[symbol - 257];
                const uint32_t length = inflate_length_base[symbol - 257] + take(r, length_extra);
                uint32_t place_bits = 0;
                const uint32_t place = full_decode(r, distances, &place_bits);
                if (place >= 30)
                {
                    die("bad distance symbol", "match");
                }
                const uint32_t distance_extra = inflate_distance_extra[place];
                const uint32_t distance = inflate_distance_base[place] + take(r, distance_extra);
                if (distance > *at || length > size - *at)
                {
                    die("bad match", "match");
                }
                for (uint32_t i = 0; i < length; i += 1)
                {
                    out[*at + i] = out[*at + i - distance];
                }
                *at += length;
                c->matches += 1;
                c->match_bytes += length;
                c->match_bits += bits + length_extra + place_bits + distance_extra;
                c->length_long += bits > 11;
                c->distance_long += place_bits > 11;
                c->length_hist[length == 3 ? 0 : length == 4 ? 1 : length <= 8 ? 2 : length <= 16 ? 3 : length <= 32 ? 4 : length <= 64 ? 5 : 6] += 1;
                c->distance_hist[distance < 8 ? 0 : distance < 16 ? 1 : distance < 32768 ? 2 : 3] += 1;
                // One entry for the whole match: its length spelled (code and extra bits) and its distance's code within
                // the table's 12 bits, a length of at most 32, and no distance of that code inside the match.
                const bool whole = bits + length_extra + place_bits <= 12 && length <= 32 && inflate_distance_base[place] >= length;
                c->whole += whole;
                c->split += !whole;
                // Why a match is no step, the first reason that holds: longer than a step copies, its codes past the
                // index, or closer than it is long (by its distance's base; `near` counts those by the distance
                // itself, which a copy that repeats a pattern would take), and how many of the long ones 64 bytes hold.
                const bool fits = bits + length_extra + place_bits <= 12;
                c->split_long += length > 32;
                c->split_long64 += length > 32 && length <= 64 && fits;
                c->split_codes += length <= 32 && !fits;
                c->split_close += length <= 32 && fits && inflate_distance_base[place] < length;
                c->split_near += length <= 32 && fits && distance < length;
                c->codes13 += length <= 32 && bits + length_extra + place_bits == 13;
                // How far back the matches reach: a load from bytes just stored waits for their stores.
                c->back_hist[distance < 32 ? 0 : distance < 64 ? 1 : distance < 128 ? 2 : distance < 256 ? 3 : distance < 1024 ? 4 : 5] += 1;
            }
        }
    }
}

static void census_stream(Census* c, const Stream* s)
{
    Reader r = { .next = s->in + 2, .end = s->in + s->in_length - 4 };
    static Full literals, distances, plain;
    uint64_t at = 0;
    bool last = false;
    while (!last)
    {
        last = take(&r, 1) != 0;
        const uint32_t type = take(&r, 2);
        if (type == 0)
        {
            r.bits >>= r.count & 7;
            r.count -= r.count & 7;
            const uint32_t length = take(&r, 16);
            const uint32_t inverse = take(&r, 16);
            if ((length ^ inverse) != 0xffff || length > s->size - at)
            {
                die("bad stored block", "stored");
            }
            for (uint32_t i = 0; i < length; i += 1)
            {
                s->expect[at + i] = (uint8_t)take(&r, 8);
            }
            at += length;
            c->stored_bytes += length;
        }
        else if (type == 1)
        {
            uint8_t lengths[288];
            memset(lengths, 8, 144);
            memset(lengths + 144, 9, 112);
            memset(lengths + 256, 7, 24);
            memset(lengths + 280, 8, 8);
            full_build(&literals, lengths, 288);
            memset(lengths, 5, 30);
            full_build(&distances, lengths, 30);
            census_symbols(c, &r, &literals, &distances, s->expect, s->size, &at);
        }
        else if (type == 2)
        {
            Header h = { 0 };
            h.literal_count = (uint16_t)(take(&r, 5) + 257);
            h.distance_count = (uint16_t)(take(&r, 5) + 1);
            const uint32_t length_count = take(&r, 4) + 4;
            if (h.literal_count > 286 || h.distance_count > 30)
            {
                die("bad dynamic header", "dynamic");
            }
            for (uint32_t i = 0; i < length_count; i += 1)
            {
                h.ordered[inflate_length_order[i]] = (uint8_t)take(&r, 3);
            }
            full_build(&plain, h.ordered, 19);
            uint32_t filled = 0;
            const uint32_t total = (uint32_t)h.literal_count + h.distance_count;
            while (filled < total)
            {
                uint32_t bits = 0;
                const uint32_t symbol = full_decode(&r, &plain, &bits);
                uint32_t repeat = 1;
                uint8_t value = (uint8_t)symbol;
                if (symbol == 16)
                {
                    repeat = 3 + take(&r, 2);
                    value = filled != 0 ? h.lengths[filled - 1] : 0;
                }
                else if (symbol == 17)
                {
                    repeat = 3 + take(&r, 3);
                    value = 0;
                }
                else if (symbol == 18)
                {
                    repeat = 11 + take(&r, 7);
                    value = 0;
                }
                if (filled + repeat > total)
                {
                    die("bad code lengths", "dynamic");
                }
                memset(h.lengths + filled, value, repeat);
                filled += repeat;
            }
            if (header_count == header_capacity)
            {
                header_capacity = header_capacity != 0 ? header_capacity * 2 : 1024;
                headers = realloc(headers, header_capacity * sizeof(Header));
                if (headers == NULL)
                {
                    die("out of memory", "headers");
                }
            }
            headers[header_count++] = h;
            full_build(&literals, h.lengths, h.literal_count);
            full_build(&distances, h.lengths + h.literal_count, h.distance_count);
            census_symbols(c, &r, &literals, &distances, s->expect, s->size, &at);
        }
        else
        {
            die("block type 3", "stream");
        }
        c->blocks[type] += 1;
    }
    if (at != s->size)
    {
        die("stream's size differs", "stream");
    }
}

// Counters: cycles, instructions, branches, branch misses, user only, one group.
static int perf_fd[4] = { -1, -1, -1, -1 };

static void perf_open(void)
{
    static const uint64_t configs[4] = { PERF_COUNT_HW_CPU_CYCLES, PERF_COUNT_HW_INSTRUCTIONS, PERF_COUNT_HW_BRANCH_INSTRUCTIONS, PERF_COUNT_HW_BRANCH_MISSES };
    for (uint32_t i = 0; i < 4; i += 1)
    {
        struct perf_event_attr attr = { 0 };
        attr.type = PERF_TYPE_HARDWARE;
        attr.size = sizeof(attr);
        attr.config = configs[i];
        attr.disabled = i == 0;
        attr.exclude_kernel = 1;
        attr.exclude_hv = 1;
        attr.read_format = PERF_FORMAT_GROUP;
        perf_fd[i] = (int)syscall(SYS_perf_event_open, &attr, 0, -1, i == 0 ? -1 : perf_fd[0], 0);
        if (perf_fd[i] < 0)
        {
            perror("census: perf_event_open (counters read 0)");
            perf_fd[0] = -1;
            break;
        }
    }
}

typedef struct Sample Sample;
struct Sample
{
    uint64_t value[5]; // cycles, instructions, branches, misses, nanoseconds
};

static uint64_t now_ns(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (uint64_t)t.tv_sec * 1000000000ull + (uint64_t)t.tv_nsec;
}

static void sample_start(Sample* s)
{
    s->value[4] = now_ns();
    if (perf_fd[0] >= 0)
    {
        ioctl(perf_fd[0], PERF_EVENT_IOC_RESET, PERF_IOC_FLAG_GROUP);
        ioctl(perf_fd[0], PERF_EVENT_IOC_ENABLE, PERF_IOC_FLAG_GROUP);
    }
}

static void sample_stop(Sample* s)
{
    uint64_t data[5] = { 0 };
    if (perf_fd[0] >= 0)
    {
        ioctl(perf_fd[0], PERF_EVENT_IOC_DISABLE, PERF_IOC_FLAG_GROUP);
        if (read(perf_fd[0], data, sizeof(data)) != (ssize_t)sizeof(data))
        {
            die("short read", "perf group");
        }
    }
    s->value[4] = now_ns() - s->value[4];
    memcpy(s->value, data + 1, 4 * sizeof(uint64_t));
}

static int compare_u64(const void* a, const void* b)
{
    const uint64_t x = *(const uint64_t*)a;
    const uint64_t y = *(const uint64_t*)b;
    return x < y ? -1 : x > y;
}

static Sample median(const Sample* samples, uint32_t count)
{
    Sample result = { 0 };
    uint64_t column[ROUNDS_MAX];
    for (uint32_t v = 0; v < 5; v += 1)
    {
        for (uint32_t i = 0; i < count; i += 1)
        {
            column[i] = samples[i].value[v];
        }
        qsort(column, count, sizeof(uint64_t), compare_u64);
        result.value[v] = column[count / 2];
    }
    return result;
}

static void print_time(const char* group, const char* row, const char* what, uint64_t streams, uint64_t bytes, Sample m)
{
    printf("time\t%s\t%s\t%s\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\n", group, row, what, streams, bytes, m.value[0], m.value[1], m.value[2], m.value[3], m.value[4]);
}

static void* map_bytes(uint64_t bytes)
{
    void* result = mmap(NULL, bytes + 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_POPULATE, -1, 0);
    if (result == MAP_FAILED)
    {
        die("mmap", "buffers");
    }
    return result;
}

static void collect(const char* path, Stream** streams, uint64_t* count, uint64_t* capacity)
{
    const int fd = open(path, O_RDONLY);
    struct stat st;
    if (fd < 0 || fstat(fd, &st) != 0)
    {
        die("cannot open", path);
    }
    const uint8_t* file = mmap(NULL, (size_t)st.st_size, PROT_READ, MAP_PRIVATE | MAP_POPULATE, fd, 0);
    if (file == MAP_FAILED)
    {
        die("cannot map", path);
    }
    close(fd);
    const Elf64_Ehdr* eh = (const Elf64_Ehdr*)file;
    if (st.st_size < (off_t)sizeof(*eh) || memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0 || eh->e_ident[EI_CLASS] != ELFCLASS64)
    {
        die("not an ELF64 object", path);
    }
    const Elf64_Shdr* sh = (const Elf64_Shdr*)(file + eh->e_shoff);
    const char* names = (const char*)file + sh[eh->e_shstrndx].sh_offset;
    for (uint32_t i = 1; i < eh->e_shnum; i += 1)
    {
        if ((sh[i].sh_flags & SHF_COMPRESSED) != 0 && sh[i].sh_type != SHT_NOBITS)
        {
            const Elf64_Chdr* ch = (const Elf64_Chdr*)(file + sh[i].sh_offset);
            if (ch->ch_type == ELFCOMPRESS_ZLIB)
            {
                if (*count == *capacity)
                {
                    *capacity = *capacity != 0 ? *capacity * 2 : 1024;
                    *streams = realloc(*streams, *capacity * sizeof(Stream));
                    if (*streams == NULL)
                    {
                        die("out of memory", "streams");
                    }
                }
                Stream s = { 0 };
                s.in = (const uint8_t*)(ch + 1);
                s.in_length = sh[i].sh_size - sizeof(*ch);
                s.size = ch->ch_size;
                s.kind = KINDS - 1;
                for (uint32_t k = 0; k + 1 < KINDS; k += 1)
                {
                    s.kind = strcmp(names + sh[i].sh_name, kind_names[k]) == 0 ? k : s.kind;
                }
                s.class = s.size < 4096 ? 0 : s.size < 65536 ? 1 : s.size < 1048576 ? 2 : 3;
                (*streams)[(*count)++] = s;
            }
        }
    }
}

static void run_group(const char* group, char** files, int file_count, uint32_t rounds, bool timed)
{
    Stream* streams = NULL;
    uint64_t count = 0;
    uint64_t capacity = 0;
    for (int i = 0; i < file_count; i += 1)
    {
        collect(files[i], &streams, &count, &capacity);
    }
    Census c = { 0 };
    uint64_t total = 0;
    for (uint64_t i = 0; i < count; i += 1)
    {
        total += streams[i].size + 64;
    }
    uint8_t* out = map_bytes(total);
    uint8_t* expect = map_bytes(total);
    memset(out, 0xa5, total);
    uint64_t at = 0;
    header_count = 0;
    const uint64_t first_header = 0;
    for (uint64_t i = 0; i < count; i += 1)
    {
        Stream* s = &streams[i];
        s->out = out + at;
        s->expect = expect + at;
        at += s->size + 64;
        c.streams += 1;
        c.in_bytes += s->in_length;
        c.out_bytes += s->size;
        c.kind_streams[s->kind] += 1;
        c.kind_in[s->kind] += s->in_length;
        c.kind_out[s->kind] += s->size;
        c.class_streams[s->class] += 1;
        c.class_in[s->class] += s->in_length;
        c.class_out[s->class] += s->size;
        census_stream(&c, s);
    }
    // Both decoders give the census's bytes.
    for (uint64_t i = 0; i < count; i += 1)
    {
        const Stream* s = &streams[i];
        if (inflate_zlib(s->in, s->in_length, s->out, s->size) != INFLATE_ERROR_NONE || memcmp(s->out, s->expect, s->size) != 0)
        {
            die("inflate.c differs", group);
        }
        memset(s->out, 0, s->size);
        uLongf length = s->size;
        if (uncompress(s->out, &length, s->in, s->in_length) != Z_OK || length != s->size || memcmp(s->out, s->expect, s->size) != 0)
        {
            die("zlib differs", group);
        }
    }
    printf("group\t%s\tstreams\t%" PRIu64 "\tin\t%" PRIu64 "\tout\t%" PRIu64 "\n", group, c.streams, c.in_bytes, c.out_bytes);
    for (uint32_t k = 0; k < KINDS; k += 1)
    {
        if (c.kind_streams[k] != 0)
        {
            printf("kind\t%s\t%s\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\n", group, kind_names[k], c.kind_streams[k], c.kind_in[k], c.kind_out[k]);
        }
    }
    for (uint32_t k = 0; k < CLASSES; k += 1)
    {
        printf("class\t%s\t%s\t%" PRIu64 "\t%" PRIu64 "\t%" PRIu64 "\n", group, class_names[k], c.class_streams[k], c.class_in[k], c.class_out[k]);
    }
    printf("blocks\t%s\tstored\t%" PRIu64 "\tfixed\t%" PRIu64 "\tdynamic\t%" PRIu64 "\tstored_bytes\t%" PRIu64 "\n", group, c.blocks[0], c.blocks[1], c.blocks[2], c.stored_bytes);
    printf("symbols\t%s\tliterals\t%" PRIu64 "\tmatches\t%" PRIu64 "\tmatch_bytes\t%" PRIu64 "\tends\t%" PRIu64 "\tliteral_bits\t%" PRIu64 "\tmatch_bits\t%" PRIu64 "\n", group, c.literals, c.matches, c.match_bytes, c.ends, c.literal_bits,
           c.match_bits);
    printf("lengths\t%s\t3\t%" PRIu64 "\t4\t%" PRIu64 "\t5-8\t%" PRIu64 "\t9-16\t%" PRIu64 "\t17-32\t%" PRIu64 "\t33-64\t%" PRIu64 "\t65-258\t%" PRIu64 "\n", group, c.length_hist[0], c.length_hist[1], c.length_hist[2], c.length_hist[3],
           c.length_hist[4], c.length_hist[5], c.length_hist[6]);
    printf("distances\t%s\t1-7\t%" PRIu64 "\t8-15\t%" PRIu64 "\t16-32767\t%" PRIu64 "\t32768\t%" PRIu64 "\n", group, c.distance_hist[0], c.distance_hist[1], c.distance_hist[2], c.distance_hist[3]);
    printf("runs\t%s\t0\t%" PRIu64 "\t1\t%" PRIu64 "\t2\t%" PRIu64 "\t3\t%" PRIu64 "\t4-7\t%" PRIu64 "\t8-15\t%" PRIu64 "\t16-up\t%" PRIu64 "\n", group, c.run_hist[0], c.run_hist[1], c.run_hist[2], c.run_hist[3], c.run_hist[4], c.run_hist[5],
           c.run_hist[6]);
    printf("long\t%s\tliteral\t%" PRIu64 "\tlength\t%" PRIu64 "\tdistance\t%" PRIu64 "\n", group, c.literal_long, c.length_long, c.distance_long);
    printf("lookups\t%s\tsteps\t%" PRIu64 "\tinflate.c\t%" PRIu64 "\tpairs\t%" PRIu64 "\tsingles\t%" PRIu64 "\twhole\t%" PRIu64 "\tsplit\t%" PRIu64 "\ttwo-literal-table\t%" PRIu64 "\n", group, c.steps, c.literals + 2 * c.matches + c.ends,
           c.pairs, c.singles, c.whole, c.split, c.pairs + c.singles + c.whole + 2 * c.split + c.ends);
    printf("splits\t%s\tlong\t%" PRIu64 "\tlong64\t%" PRIu64 "\tcodes\t%" PRIu64 "\tclose\t%" PRIu64 "\tnear\t%" PRIu64 "\tcodes13\t%" PRIu64 "\n", group, c.split_long, c.split_long64, c.split_codes, c.split_close, c.split_near, c.codes13);
    printf("back\t%s\t1-31\t%" PRIu64 "\t32-63\t%" PRIu64 "\t64-127\t%" PRIu64 "\t128-255\t%" PRIu64 "\t256-1023\t%" PRIu64 "\t1024-up\t%" PRIu64 "\n", group, c.back_hist[0], c.back_hist[1], c.back_hist[2], c.back_hist[3], c.back_hist[4], c.back_hist[5]);
    fflush(stdout);
    if (timed)
    {
        static Sample samples[CLASSES][2][ROUNDS_MAX];
        static Sample adler[ROUNDS_MAX];
        static Sample builds[ROUNDS_MAX];
        static InflateCode code_a, code_b;
#ifdef BUSTER_INFLATE_STEP_BITS
        static Sample stepped[ROUNDS_MAX];
        static InflateCodes codes;
#endif
        uint32_t sink = 0;
        for (uint32_t round = 0; round < rounds + 1; round += 1)
        {
            // Round 0 warms and isn't kept.
            const uint32_t keep = round == 0 ? 0 : round - 1;
            for (uint32_t class = 0; class < CLASSES; class += 1)
            {
                for (uint32_t turn = 0; turn < 2; turn += 1)
                {
                    const uint32_t decoder = (turn + round) & 1;
                    Sample s;
                    bool ok = true;
                    sample_start(&s);
                    for (uint64_t i = 0; i < count; i += 1)
                    {
                        const Stream* st = &streams[i];
                        if (st->class == class)
                        {
                            if (decoder == 0)
                            {
                                ok = ok && inflate_zlib(st->in, st->in_length, st->out, st->size) == INFLATE_ERROR_NONE;
                            }
                            else
                            {
                                uLongf length = st->size;
                                ok = ok && uncompress(st->out, &length, st->in, st->in_length) == Z_OK;
                            }
                        }
                    }
                    sample_stop(&s);
                    if (!ok)
                    {
                        die("a timed decode failed", group);
                    }
                    samples[class][decoder][keep] = s;
                }
            }
            Sample s;
            sample_start(&s);
            for (uint64_t i = 0; i < count; i += 1)
            {
                sink += inflate_adler32_vector(streams[i].out, streams[i].size);
            }
            sample_stop(&s);
            adler[keep] = s;
            sample_start(&s);
            for (uint64_t i = first_header; i < header_count; i += 1)
            {
                const Header* h = &headers[i];
                sink += inflate_build(&code_a, INFLATE_ALPHABET_PLAIN, h->ordered, 19);
                sink += inflate_build(&code_a, INFLATE_ALPHABET_LITERALS, h->lengths, h->literal_count);
                sink += inflate_build(&code_b, INFLATE_ALPHABET_DISTANCES, h->lengths + h->literal_count, h->distance_count);
            }
            sample_stop(&s);
            builds[keep] = s;
#ifdef BUSTER_INFLATE_STEP_BITS
            // The same builds into one block's codes, then the block's steps.
            sample_start(&s);
            for (uint64_t i = first_header; i < header_count; i += 1)
            {
                const Header* h = &headers[i];
                sink += inflate_build(&codes.literals, INFLATE_ALPHABET_PLAIN, h->ordered, 19);
                sink += inflate_build(&codes.literals, INFLATE_ALPHABET_LITERALS, h->lengths, h->literal_count);
                sink += inflate_build(&codes.distances, INFLATE_ALPHABET_DISTANCES, h->lengths + h->literal_count, h->distance_count);
                inflate_steps(&codes);
                sink += codes.steps[h->literal_count];
            }
            sample_stop(&s);
            stepped[keep] = s;
#endif
        }
        for (uint32_t class = 0; class < CLASSES; class += 1)
        {
            if (c.class_streams[class] != 0)
            {
                print_time(group, class_names[class], "inflate.c", c.class_streams[class], c.class_out[class], median(samples[class][0], rounds));
                print_time(group, class_names[class], "zlib", c.class_streams[class], c.class_out[class], median(samples[class][1], rounds));
            }
        }
        print_time(group, "all", "adler32", c.streams, c.out_bytes, median(adler, rounds));
        print_time(group, "all", "builds", header_count, c.out_bytes, median(builds, rounds));
#ifdef BUSTER_INFLATE_STEP_BITS
        print_time(group, "all", "builds+steps", header_count, c.out_bytes, median(stepped, rounds));
#endif
        fprintf(stderr, "census: %s: sink %u\n", group, sink);
    }
    fflush(stdout);
    free(streams);
    munmap(out, total + 4096);
    munmap(expect, total + 4096);
}

int main(int argc, char** argv)
{
    uint32_t rounds = 9;
    bool timed = true;
    int i = 1;
    while (i < argc && strcmp(argv[i], "--group") != 0)
    {
        if (strcmp(argv[i], "--rounds") == 0 && i + 1 < argc)
        {
            rounds = (uint32_t)atoi(argv[i + 1]);
            i += 2;
        }
        else if (strcmp(argv[i], "--no-time") == 0)
        {
            timed = false;
            i += 1;
        }
        else
        {
            die("unknown option", argv[i]);
        }
    }
    if (rounds == 0 || rounds > ROUNDS_MAX || i >= argc)
    {
        die("usage", "census [--rounds N] [--no-time] --group NAME FILE.o...");
    }
    if (timed)
    {
        perf_open();
    }
    printf("zlib\t%s\n", zlibVersion());
    printf("columns\ttime\tgroup\tclass\twhat\tstreams\tout_bytes\tcycles\tinstructions\tbranches\tbranch_misses\tns\n");
    while (i < argc)
    {
        const char* group = i + 1 < argc ? argv[i + 1] : "";
        int first = i + 2;
        int last = first;
        while (last < argc && strcmp(argv[last], "--group") != 0)
        {
            last += 1;
        }
        if (first >= last)
        {
            die("a group without objects", group);
        }
        run_group(group, argv + first, last - first, rounds, timed);
        i = last;
    }
    return 0;
}
