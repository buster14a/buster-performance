// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Read a just-built function, including the tables captured at the same point.
#define main compare_modules
#include "../../irdiff.c"
#undef main
#include <buster/compiler/opt/ir_text.c>
int main(int argc, char** argv)
{
    Dump d = { 0 };
    if (argc != 2 || !read_dump(argv[1], &d) || d.module.func_count != 1u) return 2;
    size_t bytes = 0, cap = 64u << 20;
    char* text = malloc(cap);
    if (!text || !wf_opt_print_func_ir(&d.module, 0, text, cap, &bytes)) return 3;
    if (fwrite(text, 1, bytes, stdout) != bytes) return 4;
    free(text);
    wf_opt_mod_destroy(&d.module);
    free(d.buf);
    return ferror(stdout) ? 5 : 0;
}
