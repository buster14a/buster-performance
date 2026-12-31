extern int a[];
int before(void) { return a[1]; }
int a[3] = { 7, 8, 9 };
int after(void) { return (int)(sizeof a / sizeof a[0]); }
int main(void) { return before() == 8 && after() == 3 ? 0 : 1; }
