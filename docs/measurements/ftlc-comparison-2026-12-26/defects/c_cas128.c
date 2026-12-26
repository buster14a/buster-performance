#include <stdio.h>
int main(void) { unsigned __int128 o = 7, want = 5, put = 9; _Bool ok = __atomic_compare_exchange_n(&o, &want, put, 0, 5, 5);
  printf("%d %llu %llu\n", ok, (unsigned long long)want, (unsigned long long)o); want = 7; ok = __atomic_compare_exchange_n(&o, &want, put, 0, 5, 5); printf("%d %llu %llu\n", ok, (unsigned long long)want, (unsigned long long)o); }
