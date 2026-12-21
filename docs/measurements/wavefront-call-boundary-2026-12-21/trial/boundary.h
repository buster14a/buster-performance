#ifndef BOUNDARY_H
#define BOUNDARY_H

int byte_arg(unsigned char x);
int half_arg(unsigned short x);
int across(int a, unsigned char b, int c, unsigned short d);
int seventh(int a, int b, int c, int d, int e, int f, unsigned char g);
unsigned char byte_result(unsigned x);
unsigned short half_result(unsigned x);
unsigned char branch_result(int pick, int a, int b);
unsigned short negative_result(int a, int b);
int score(float x);
int mixed(double x, float y, int z);
int by_callback(int tag, float x);
int choose(unsigned char x, float y);

void run_cases(int *values);

#endif
