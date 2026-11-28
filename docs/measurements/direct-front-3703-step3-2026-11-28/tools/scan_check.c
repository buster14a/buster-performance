// Development check of pass A (c_direct_lex.c's FastScan) against a reading written a second way: a forward byte
// machine over the whole text. Not part of the product: the product's tests are test-direct's frozen cases.
//   scan_check FILE...            the files
//   scan_check --random N SEED    N random texts of the bytes the scan decides on
#define _GNU_SOURCE
#include "buster/compiler/c_direct.h"
#include "buster/compiler/c_direct_lex.c"

enum { R_CODE = 0, R_COMMENT = 1, R_QUOTE = 2, R_TAIL = 3 };

static bool ref_blank(uint8_t c) { return c == ' ' || c == '\t' || c == '\f' || c == '\v'; }

// The splice (fast_skip_splices's) that starts at the backslash s[at]: its length, or 0.
static size_t ref_splice(const uint8_t* s, size_t n, size_t at)
{
    size_t q = at + 1;
    while (q < n && ref_blank(s[q])) { q += 1; }
    if (q < n && (s[q] == '\n' || s[q] == '\r'))
    {
        const uint8_t newline = s[q];
        q += 1;
        if (q < n && (s[q] == '\n' || s[q] == '\r') && s[q] != newline) { q += 1; }
        return q - at;
    }
    return 0;
}

static size_t ref_modes(const uint8_t* s, size_t n, size_t from, bool from_bol, uint8_t* mode, uint32_t* directives)
{
    size_t count = 0;
    size_t i = from;
    bool bol = from_bol;
    memset(mode, R_CODE, n);
    while (i < n)
    {
        const uint8_t c = s[i];
        if (c == '/' && i + 1 < n && s[i + 1] == '*')
        {
            size_t j = i + 2;
            while (j + 1 < n && !(s[j] == '*' && s[j + 1] == '/')) { j += 1; }
            j = j + 1 < n ? j + 2 : n;
            memset(mode + i, R_COMMENT, j - i);
            i = j;
            continue;
        }
        if (c == '/' && i + 1 < n && s[i + 1] == '/')
        {
            size_t j = i + 2;
            while (j < n && !(s[j] == '\n' && !(s[j - 1] == '\\' || (s[j - 1] == '\r' && s[j - 2] == '\\')))) { j += 1; }
            memset(mode + i, R_COMMENT, j - i);
            i = j;
            continue;
        }
        if (c == '\n')
        {
            const bool spliced = i >= 1 && (s[i - 1] == '\\' || (s[i - 1] == '\r' && i >= 2 && s[i - 2] == '\\'));
            if (!spliced) { bol = true; }
            i += 1;
            continue;
        }
        if (c == ' ' || c == '\t' || c == '\r' || c == '\f' || c == '\v') { i += 1; continue; }
        if (c == '"' || c == '\'')
        {
            size_t j = i + 1;
            mode[i] = R_QUOTE;
            while (j < n && s[j] != c && s[j] != '\n')
            {
                if (s[j] == '\\' && j + 1 < n)
                {
                    // The skipped groups' reading: a splice with blanks goes on; any other backslash takes a byte.
                    const size_t splice = (ref_blank(s[j + 1]) || s[j + 1] == '\r') ? ref_splice(s, n, j) : 0;
                    const size_t taken = splice != 0 ? splice : 2;
                    memset(mode + j, R_TAIL, taken);
                    j += taken;
                }
                else
                {
                    mode[j] = R_TAIL;
                    j += 1;
                }
            }
            if (j < n && s[j] == c) { mode[j] = R_TAIL; j += 1; }
            bol = false;
            i = j;
            continue;
        }
        if (c == '\\' && i + 1 < n && (s[i + 1] == '\n' || (s[i + 1] == '\r' && i + 2 < n && s[i + 2] == '\n')))
        {
            // A line splice in code: the line goes on.
            i += 1;
            continue;
        }
        if (c == '#' && bol) { directives[count] = (uint32_t)i; count += 1; }
        bol = false;
        i += 1;
    }
    return count;
}

static uint64_t failures;

static void check(const uint8_t* text, size_t size, uint32_t step, const char* what, uint64_t seed)
{
    uint8_t* const mode = (uint8_t*)malloc(size + 1);
    uint32_t* const ref_dirs = (uint32_t*)malloc((size + 1) * 4);
    const size_t ref_count = ref_modes(text, size, 0, true, mode, ref_dirs);
    const size_t blocks = (size + 63) / 64;
    uint64_t* const all = (uint64_t*)calloc(2 * blocks + 4, 8);
    uint32_t* const dirs = (uint32_t*)malloc((size + 64) * 4);
    size_t dir_count = 0;
    FastScan scan = { 0 };
    scan.masks = (uint64_t*)malloc((2 * (size_t)step + 2) * 16);
    scan.directives = (uint32_t*)malloc(BUSTER_FSCAN_DIRECTIVES * 4);
    scan.step_blocks = step;
    fast_scan_start(&scan, 0, true);
    uint64_t done = 0;
    bool more = true;
    while (more)
    {
        // Each step keeps only its own blocks: the reader has passed the ones before.
        more = fast_scan_step(&scan, text, size, (uint64_t)scan.end_block * 64u, 0, false);
        for (uint64_t b = done; b < scan.end_block; b += 1)
        {
            all[2 * b] = fast_scan_words(&scan, b)[0];
            all[2 * b + 1] = fast_scan_words(&scan, b)[1];
        }
        for (uint32_t d = 0; d < scan.directive_count; d += 1)
        {
            if (dir_count == 0 || scan.directives[d] > dirs[dir_count - 1]) { dirs[dir_count++] = scan.directives[d]; }
        }
        done = scan.end_block;
    }
    bool ok = done == blocks && scan.ended;
    size_t at = 0;
    for (size_t i = 0; ok && i < size; i += 1)
    {
        const uint32_t comment = (uint32_t)((all[2 * (i >> 6)] >> (i & 63)) & 1u);
        const uint32_t tail = (uint32_t)((all[2 * (i >> 6) + 1] >> (i & 63)) & 1u);
        ok = comment == (mode[i] == R_COMMENT) && tail == (mode[i] == R_TAIL);
        at = i;
    }
    if (ok) { ok = dir_count == ref_count && memcmp(dirs, ref_dirs, ref_count * 4) == 0; }
    if (!ok)
    {
        failures += 1;
        if (failures <= 5)
        {
            fprintf(stderr, "DIFFERS: %s seed %llu size %zu step %u at %zu (blocks %zu done %llu), directives %zu ref %zu\n", what, (unsigned long long)seed, size, step, at, blocks,
                    (unsigned long long)done, dir_count, ref_count);
            const size_t lo = at > 80 ? at - 80 : 0;
            const size_t hi = at + 40 < size ? at + 40 : size;
            fprintf(stderr, "  text[%zu..%zu]: ", lo, hi);
            for (size_t i = lo; i < hi; i += 1) { const uint8_t c = text[i]; if (c == '\n') { fputs("\\n", stderr); } else if (c == '\r') { fputs("\\r", stderr); } else if (c < 32 || c > 126) { fprintf(stderr, "\\x%02x", c); } else { fputc(c, stderr); } }
            fprintf(stderr, "\n  ref:  ");
            for (size_t i = lo; i < hi; i += 1) { fputc("cCqT"[mode[i]], stderr); }
            fprintf(stderr, "\n  scan: ");
            for (size_t i = lo; i < hi; i += 1) { fputc(((all[2 * (i >> 6)] >> (i & 63)) & 1u) ? 'C' : ((all[2 * (i >> 6) + 1] >> (i & 63)) & 1u) ? 'T' : '.', stderr); }
            fprintf(stderr, "\n");
            fprintf(stderr, "  scan dirs:");
            for (size_t i = 0; i < dir_count; i += 1) { fprintf(stderr, " %u", dirs[i]); }
            fprintf(stderr, "\n  ref dirs: ");
            for (size_t i = 0; i < ref_count; i += 1) { fprintf(stderr, " %u", ref_dirs[i]); }
            fprintf(stderr, "\n");
            for (size_t i = 0; i < dir_count && i <= ref_count; i += 1)
            {
                if (i == ref_count || dirs[i] != ref_dirs[i])
                {
                    const size_t a = dirs[i] > 30 ? dirs[i] - 30 : 0;
                    fprintf(stderr, "  first extra at %u: ", dirs[i]);
                    for (size_t k = a; k < dirs[i] + 3 && k < size; k += 1) { const uint8_t c = text[k]; if (c == '\n') { fputs("\\n", stderr); } else if (c == '\r') { fputs("\\r", stderr); } else if (c < 32 || c > 126) { fprintf(stderr, "\\x%02x", c); } else { fputc(c, stderr); } }
                    fprintf(stderr, "\n   modes: ");
                    for (size_t k = a; k < dirs[i] + 3 && k < size; k += 1) { fputc("cCqT"[mode[k]], stderr); }
                    fprintf(stderr, "\n");
                    break;
                }
            }
        }
    }
    // A scan that starts again at a place a reader may stand (code, by the reference) gives the same words from there.
    for (uint32_t trial = 0; ok && trial < 3u && size != 0; trial += 1)
    {
        size_t start = (size_t)((seed * 2654435761u + trial * 40503u) % size);
        while (start < size && mode[start] != R_CODE) { start += 1; }
        // Not inside a literal's opening quote's successor: the byte before must not open a literal or be a backslash
        // (a splice's or an escape's), and the place must not follow "/" that opens a comment.
        if (start >= size || (start != 0 && (mode[start - 1] == R_QUOTE || text[start - 1] == '\\' || (mode[start - 1] == R_COMMENT && mode[start] == R_COMMENT)))) { continue; }
        if (start != 0 && text[start - 1] == '\r' && start >= 2 && text[start - 2] == '\\') { continue; }
        // Whether a line starts there, by the reference: walk back over blanks and comments.
        bool bol = true;
        {
            size_t q = start;
            while (q != 0)
            {
                q -= 1;
                const uint8_t c = text[q];
                if (mode[q] == R_COMMENT || c == ' ' || c == '\t' || c == '\r' || c == '\f' || c == '\v') { continue; }
                if (c == '\n' && mode[q] == R_CODE)
                {
                    size_t b = q;
                    if (b != 0 && text[b - 1] == '\r') { b -= 1; }
                    if (b != 0 && text[b - 1] == '\\') { q = b - 1; continue; }
                    bol = true;
                }
                else { bol = false; }
                break;
            }
        }
        uint8_t* const mode2 = (uint8_t*)malloc(size + 1);
        uint32_t* const ref2 = (uint32_t*)malloc((size + 1) * 4);
        const size_t count2 = ref_modes(text, size, start, bol, mode2, ref2);
        fast_scan_start(&scan, start, bol);
        size_t dir2 = 0;
        uint64_t done2 = start >> 6;
        bool more2 = true;
        bool same = true;
        while (more2 && same)
        {
            more2 = fast_scan_step(&scan, text, size, (uint64_t)scan.end_block * 64u, 0, false);
            for (uint64_t b = done2; b < scan.end_block && same; b += 1)
            {
                for (uint32_t k = 0; k < 64 && b * 64 + k < size && same; k += 1)
                {
                    const size_t i = b * 64 + k;
                    if (i < start) { continue; }
                    const uint32_t comment = (uint32_t)((fast_scan_words(&scan, b)[0] >> k) & 1u);
                    const uint32_t tail = (uint32_t)((fast_scan_words(&scan, b)[1] >> k) & 1u);
                    same = comment == (mode2[i] == R_COMMENT) && tail == (mode2[i] == R_TAIL);
                    if (!same && failures < 5) { fprintf(stderr, "RESTART DIFFERS: %s seed %llu size %zu step %u start %zu at %zu\n", what, (unsigned long long)seed, size, step, start, i); }
                }
            }
            for (uint32_t d = 0; d < scan.directive_count && same; d += 1)
            {
                if (dir2 == 0 || scan.directives[d] > dirs[dir2 - 1]) { dirs[dir2++] = scan.directives[d]; }
            }
            done2 = scan.end_block;
        }
        if (same && !(dir2 == count2 && memcmp(dirs, ref2, count2 * 4) == 0))
        {
            same = false;
            if (failures < 5) { fprintf(stderr, "RESTART DIRECTIVES DIFFER: %s seed %llu size %zu step %u start %zu bol %d: %zu ref %zu\n", what, (unsigned long long)seed, size, step, start, (int)bol, dir2, count2); }
        }
        if (!same) { failures += 1; ok = false; }
        free(ref2);
        free(mode2);
    }
    free(scan.directives);
    free(scan.masks);
    free(dirs);
    free(all);
    free(ref_dirs);
    free(mode);
}

static uint64_t rng_state;
static uint32_t rng(void)
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 7;
    rng_state ^= rng_state << 17;
    return (uint32_t)(rng_state >> 16);
}

int main(int argc, char** argv)
{
    if (argc >= 4 && strcmp(argv[1], "--random") == 0)
    {
        static const char alphabet[] = "//**\"\"''\\\\\\\n\n\n\r##  \t\ta0.eRuN+x;";
        const uint64_t count = strtoull(argv[2], NULL, 10);
        const uint64_t seed0 = strtoull(argv[3], NULL, 10);
        uint8_t* const buffer = (uint8_t*)malloc(8192 + 64);
        for (uint64_t t = 0; t < count; t += 1)
        {
            rng_state = (seed0 + t) * 0x9E3779B97F4A7C15ull + 1;
            const uint32_t size = rng() % (t % 16 == 0 ? 4096u : 400u);
            const uint32_t density = 1 + rng() % 6;   // how often a special byte
            for (uint32_t i = 0; i < size; i += 1)
            {
                buffer[i] = rng() % density == 0 ? (uint8_t)alphabet[rng() % (sizeof(alphabet) - 1)] : (uint8_t)"ab c\n"[rng() % 5];
            }
            // An exact-size copy, so that a read past the text's end is a sanitizer's finding.
            uint8_t* const text = (uint8_t*)malloc(size + 1);
            memcpy(text, buffer, size);
            check(text, size, 1 + rng() % 4, "random", seed0 + t);
            free(text);
        }
        free(buffer);
    }
    else
    {
        for (int i = 1; i < argc; i += 1)
        {
            FILE* const file = fopen(argv[i], "rb");
            if (file == NULL) { continue; }
            fseek(file, 0, SEEK_END);
            const long size = ftell(file);
            fseek(file, 0, SEEK_SET);
            uint8_t* const text = (uint8_t*)malloc((size_t)size + 1);
            if (fread(text, 1, (size_t)size, file) == (size_t)size)
            {
                check(text, (size_t)size, BUSTER_FSCAN_STEP_BLOCKS, argv[i], 0);
                check(text, (size_t)size, 3, argv[i], 1);
            }
            free(text);
            fclose(file);
        }
    }
    printf("%llu differ\n", (unsigned long long)failures);
    return failures != 0;
}
