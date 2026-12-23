// buster#6135, X0.5: how far apart the reader's visits to the tapes are. usage: revisits TRACE...  (read_trace.h's rows)
//
// The tapes are cut into blocks: 64 tokens of the text tape (320 bytes), 64 typed entries (576) and 64 member types (256).
// For each visit to a block, the distance is the size of all other tape blocks visited since the visit before: what a cache
// must hold, at least, to still have it. The first visit to a block of the text tape counts from its writing by the text
// pass, which wrote the whole tape in order. Other tables aren't counted: distances are lower bounds.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BLOCKS (1u << 18)
#define VISITS (1u << 24)
static const uint32_t block_bytes[3] = { 320, 576, 256 };
static const char* const pass_names[5] = { "declarations", "definitions", "plain bodies", "class instances", "function instances" };
#define CLASSES 5u
static const uint64_t bounds[CLASSES] = { 48u << 10, 256u << 10, 1u << 20, 4u << 20, UINT64_MAX };

static uint32_t last[3 * BLOCKS]; // the time of a block's last visit, plus 1
static uint64_t* tree;            // sizes of the blocks at the time of their last visit

static void change(uint32_t at, int64_t by)
{
    for (uint32_t i = at + 1u; i <= VISITS; i += i & (0u - i))
    {
        tree[i] += (uint64_t)by;
    }
}

static uint64_t sum_to(uint32_t at)
{
    uint64_t r = 0;
    for (uint32_t i = at; i != 0; i &= i - 1u)
    {
        r += tree[i];
    }
    return r;
}

int main(int argc, char** argv)
{
    printf("trace\tpass\tvisits\tKiB\tfirst\tto_48K\tto_256K\tto_1M\tto_4M\tover_4M\tmedian_KiB\n");
    for (int a = 1; a < argc; a += 1)
    {
        FILE* const f = fopen(argv[a], "rb");
        uint32_t row[4];
        uint32_t time = 0;
        static uint64_t count[5][CLASSES + 1u];
        static uint64_t bytes[5];
        uint64_t* const distances[5] = { malloc(8u * VISITS / 4u), malloc(8u * VISITS / 4u), malloc(8u * VISITS / 4u), malloc(8u * VISITS / 4u), malloc(8u * VISITS / 4u) };
        uint32_t n[5] = { 0 };
        uint32_t tokens = 0;
        if (f == NULL)
        {
            perror(argv[a]);
            return 2;
        }
        free(tree);
        tree = (uint64_t*)calloc(VISITS + 1u, 8u);
        memset(last, 0, sizeof(last));
        memset(count, 0, sizeof(count));
        memset(bytes, 0, sizeof(bytes));
        while (fread(row, sizeof(row), 1, f) == 1)
        {
            tokens = row[1] == 0 && row[3] > tokens ? row[3] : tokens;
        }
        rewind(f);
        // The text pass writes the tape.
        for (uint32_t b = 0; b <= tokens / 64u; b += 1)
        {
            change(time, block_bytes[0]);
            last[b] = ++time;
        }
        uint32_t before = UINT32_MAX;
        while (fread(row, sizeof(row), 1, f) == 1)
        {
            for (uint32_t b = row[2] / 64u; b <= (row[3] - 1u) / 64u; b += 1)
            {
                const uint32_t id = row[1] * BLOCKS + b;
                const uint32_t pass = row[0];
                if (id != before)
                {
                    const uint32_t size = block_bytes[row[1]];
                    if (last[id] != 0)
                    {
                        const uint64_t distance = sum_to(time) - sum_to(last[id]);
                        uint32_t c = 0;
                        while (distance > bounds[c])
                        {
                            c += 1;
                        }
                        count[pass][c] += 1;
                        distances[pass][n[pass]++] = distance;
                        change(last[id] - 1u, -(int64_t)size);
                    }
                    else
                    {
                        count[pass][CLASSES] += 1;
                    }
                    bytes[pass] += size;
                    change(time, size);
                    last[id] = ++time;
                    if (time >= VISITS - 1u)
                    {
                        fprintf(stderr, "revisits: too many visits\n");
                        return 2;
                    }
                }
                before = id;
            }
        }
        fclose(f);
        const char* const slash = strrchr(argv[a], '/');
        for (uint32_t p = 0; p < 5u; p += 1)
        {
            uint64_t all = 0;
            for (uint32_t c = 0; c <= CLASSES; c += 1)
            {
                all += count[p][c];
            }
            int compare(const void*, const void*);
            qsort(distances[p], n[p], 8, compare);
            printf("%s\t%s\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\t%llu\n", slash != NULL ? slash + 1 : argv[a], pass_names[p], (unsigned long long)all, (unsigned long long)(bytes[p] >> 10),
                   (unsigned long long)count[p][CLASSES], (unsigned long long)count[p][0], (unsigned long long)count[p][1], (unsigned long long)count[p][2], (unsigned long long)count[p][3],
                   (unsigned long long)count[p][4], n[p] != 0 ? (unsigned long long)(distances[p][n[p] / 2u] >> 10) : 0ull);
            free(distances[p]);
        }
    }
    return 0;
}

int compare(const void* a, const void* b)
{
    const uint64_t x = *(const uint64_t*)a;
    const uint64_t y = *(const uint64_t*)b;
    return x < y ? -1 : x > y;
}
