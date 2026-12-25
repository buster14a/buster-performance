#define main eq_main
#include "wf_equiv.c"
#undef main
// The self-test's parts for the lists, the layer and the untested forms alone. With an argument also a sample of the forms.
int main(int argc, char** argv)
{
    EqOptions opt = { .clang = "clang", .objdump = "llvm-objdump", .jobs = 2u };
    static EqCpuTest t; static EqRun run;
    snprintf(opt.dir, sizeof(opt.dir), "/dev/shm/wf_quick_XXXXXX");
    if (mkdtemp(opt.dir) == NULL) return 9;
    bool ok = eq_test_proofs();
    ok = eq_test_written_layer(&opt) && ok;
    ok = eq_test_immediates(&opt) && ok;
    ok = eq_test_layers(&opt) && ok;
    ok = eq_test_reports(&opt) && ok;
    if (argc > 1) { eq_open_run(&run); eq_open_cpu_test(&t, &run); (void)eq_test_wide_forms(&opt, &t); ok = t.failed == 0u && ok; }
    eq_remove_directory(opt.dir);
    printf("%s\n", ok ? "PASS" : "FAIL"); (void)argv;
    return ok ? 0 : 1;
}
