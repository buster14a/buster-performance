#include "buster/compiler/c_direct.h"
int main(int argc, char** argv) { return argc > 1 ? 0 : run_c_direct_tests(argc, argv); }
