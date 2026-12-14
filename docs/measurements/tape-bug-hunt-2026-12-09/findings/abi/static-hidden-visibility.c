static int st __attribute__((visibility("hidden"))); static int sf(void) __attribute__((visibility("hidden"))); static int sf(void) { return st; }
int main(void) { return sf(); }
