// The compiler of the same checkout as a library of its own: it compiles the source first and hands over its engine, with all types, members, signatures and symbols.
// A library, so that the code that lowers the operators in pipe4 stands at other addresses: no predictor and no cache has seen it when the chain starts.
#include <stdint.h>
// Where the strings of each function body are in this engine's source (lib.sh puts the call where buster's own recorder has its call): the recording has the places of another process.
static uint32_t *lvx_w, lvx_n, lvx_m;
static void lvx_put(uint32_t v) { if (lvx_n == lvx_m) { lvx_m = lvx_m * 2 + 65536; lvx_w = __builtin_realloc(lvx_w, 4ull * lvx_m); } lvx_w[lvx_n++] = v; }
#define LVX_BODY(eng, id, a, z) do { const uint32_t at = lvx_n + 2; lvx_put(id); lvx_put((z) - (a)); lvx_put(0); for (uint32_t i = (a); i < (z); i += 1) if ((eng)->tok_kind[i] == 3) { lvx_put((eng)->tok_data[i]); lvx_w[at] += 1; } } while (0)
#include <buster/compiler/unit.c>
#include <buster/compiler/cli.c>
static WfEngine eng_; static WfCli cli_;
__attribute__((visibility("default"))) WfEngine* leave_engine(int argc, char** argv)
{
    WfCli* cli = &cli_;
    for (int i = 1; i < argc; i += 1) wf_cli_take(cli, argc, argv, &i);
    if (cli->in_count != 1 || !wf_engine_init_ex(&eng_, BUSTER_WF_SLAB_BYTES, BUSTER_WF_INIT_UNITY)) { fprintf(stderr, "no engine (%u inputs)\n", cli->in_count); exit(2); }
    eng_.envp = __environ; wf_cli_apply(cli, &eng_);
    if (!wf_compile_unit(&eng_, cli->in_files[0], false)) { fprintf(stderr, "the unit doesn't compile: %s\n", eng_.fail_reason ? eng_.fail_reason : "?"); exit(2); }
    return &eng_;
}
__attribute__((visibility("default"))) const uint32_t* leave_strings(uint32_t* n) { *n = lvx_n; return lvx_w; }
