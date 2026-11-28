// The direct path's unit tests alone, for a sanitizer build of the one unity (c_direct.c): test-direct's. A test that
// runs the compiler runs this executable with its arguments (the driver's admission): that run fails at once, and so
// does that test here.
int run_c_direct_tests(int argc, char** argv);
int main(int argc, char** argv)
{
    return argc > 1 ? 2 : run_c_direct_tests(argc - 1, argv + 1);
}
