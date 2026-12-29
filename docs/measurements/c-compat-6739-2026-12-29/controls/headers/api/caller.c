#include <stdio.h>

void check_uc(unsigned char *, volatile unsigned char *);
void check_us(unsigned char *, volatile unsigned short *);
void check_ui(unsigned char *, volatile unsigned int *);
void check_ul(unsigned char *, volatile unsigned long *);
void check_ull(unsigned char *, volatile unsigned long long *);

int main(void)
{
    unsigned char data[420] = {0};
    volatile unsigned char uc = 8;
    check_uc(data + 0, &uc);
    volatile unsigned short us = 8;
    check_us(data + 84, &us);
    volatile unsigned int ui = 8;
    check_ui(data + 168, &ui);
    volatile unsigned long ul = 8;
    check_ul(data + 252, &ul);
    volatile unsigned long long ull = 8;
    check_ull(data + 336, &ull);
    for (int i = 0; i < 420; ++i) {
        printf("%d%c", (int)data[i], i % 6 == 5 ? '\n' : '\t');
    }
    return 0;
}
