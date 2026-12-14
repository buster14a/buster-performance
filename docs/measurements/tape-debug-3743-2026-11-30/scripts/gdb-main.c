long run(long);
static void stop(long line) { (void)line; }
int main(void) { return (int)run((long)stop); }
