#include <tests/test.h>
#include <signal.h>
#include <stdlib.h>
#include <unistd.h>
BUSTER_TEST(first) { BUSTER_CHECK(1); BUSTER_CHECK(2 > 1); }
BUSTER_TEST(crashes) { BUSTER_CHECK(1); volatile int* p = 0; *p = 1; }
BUSTER_TEST(second) { BUSTER_CHECK(1); }
BUSTER_TEST(exits) { exit(7); }
BUSTER_TEST(quits) { _exit(0); }
BUSTER_TEST(fails) { BUSTER_CHECK(1 == 2); }
BUSTER_TEST(empty) { }
BUSTER_TEST(aborts) { abort(); }
BUSTER_TEST(last) { BUSTER_CHECK(1); }
