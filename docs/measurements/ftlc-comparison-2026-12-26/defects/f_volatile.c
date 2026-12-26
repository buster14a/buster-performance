#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
/* A read of a volatile object is a side effect (C17 5.1.2.3p2): each must fault once on a closed page. */
static volatile int faults; static char *page;
static void on(int s) { (void)s; faults++; mprotect(page, 4096, PROT_READ | PROT_WRITE); }
#define TEST(T) do { volatile T *p = (volatile T *)page; mprotect(page, 4096, PROT_NONE); faults = 0; *p; printf("%s:%d ", #T, faults); } while (0)
int main(void) { page = mmap(0, 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0); signal(SIGSEGV, on); TEST(int); TEST(double); TEST(long double); TEST(__int128); TEST(char); printf("\n"); }
