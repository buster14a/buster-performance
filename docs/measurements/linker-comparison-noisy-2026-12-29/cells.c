// The log ratio of each cell of the noisy rows: cells DIRECTORY
#define _GNU_SOURCE
#define main wfb_main
#include "bench.c"
#undef main
int main(int c, char** v)
{
    (void)c; LinkerSettings s = { .only = "all" };
    const char* last = wfb_corpora_ask(wfb_text("tail -n 1 '%s/raw/hello_pie-one-0.raw' 2>/dev/null", v[1])); char id[32], in[32]; if (sscanf(last, "complete linker=%16s inputs=%16s", id, in) != 2) return 1; s.identity = wfb_text("%s", id); s.linked = wfb_text("%s", in);
    for (uint32_t w = 0; w < BUSTER_LINKER_ROWS; w++) if (linker_row_wanted(&s, w)) { LinkerRow* r = linker_row(v[1], &s, w); for (uint32_t h = 0, f = 0; h < BUSTER_LINKER_TRIES; f = r->ends[h++]) if (r->ends[h] > f) printf("%s %u %d %.6f\n", linker_row_name(w), h, r->noisy, log(linker_rounds(r, LINKER_HEAD, f, r->ends[h]).middle)); free(r); }
    return 0;
}
