// const pointer objects (and const arrays of pointers) that need a relocation: the tape path puts them in writable
// .data; clang and the full pipeline in .data.rel.ro (read-only after relocation). A const struct with a pointer
// member does go to .data.rel.ro by tape, so only pointer objects and arrays of them differ.
// The write below is undefined behaviour and only shows the page protection: clang's and --no-tape's programs die
// with SIGSEGV (RELRO), the tape path's exits 0.
int a; const int *const pa = &a; const char *const names[] = { "a", "b" }; static void f(void) { } void (*const pf)(void) = f;
const struct { int n; const char *s; } t = { 1, "x" };
int main(void) { *(const int **)&pa = 0; return 0; }
