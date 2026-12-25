#define _GNU_SOURCE
#define BUSTER_WF_ENABLE_TRACE 0
#define BUSTER_WF_OPT 1
#define BUSTER_WF_OPT_TEST_METRICS 1
#include <buster/compiler/c_wavefront.c>
#include "wf_cli.c"
#include "wf_opt_cli.c"
#include "wf_opt_ir_test.c"
int main(void) { return test_vector_operations() && test_vector_arithmetic() ? 0 : 1; }
