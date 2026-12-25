/* One loop of ten turns, entered N times: ten in all. An empty block stands in front of the loop, and it falls into it. */
int printf(const char*, ...);
__attribute__((noinline)) int turn(int* p, int turns) { int s = 0; for (int i = 0; i < turns; i += 1) { s += p[i]; } return s; }
__attribute__((noinline)) int run(int* p, int entries, int turns)
{
    int s = 0;
    for (int e = 0; e < entries; e += 1)
    {
        int i = turns;
        do { s ^= p[i & 7]; p[(i + 1) & 7] = s; i -= 1; } while (i != 0);
    }
    return s;
}
int main(void) { int a[8] = { 1, 2, 3, 4, 5, 6, 7, 8 }; printf("%d %d\n", run(a, ENTRIES, TURNS), turn(a, 8)); return 0; }
