unsigned char before = 0;
unsigned char limit[268435456] __attribute__((aligned(4096)));
int check_budget(void) {
    if (((unsigned long)limit & 4095ul) || before || limit[0] || limit[268435455]) return 1;
    limit[0] = 5; limit[268435455] = 8; before = 3;
    return (int)limit[0]+limit[268435455]+before == 16 ? 0 : 2;
}
