struct S { int a __attribute__((weak)); } __attribute__((weak));
enum E { A } __attribute__((weak));
int *x __attribute__((returns_nonnull));
int *y __attribute__((noescape));
void f(int a __attribute__((noescape)));
typedef int T __attribute__((visibility("hidden")));
int z __attribute__((warn_unused_result));
