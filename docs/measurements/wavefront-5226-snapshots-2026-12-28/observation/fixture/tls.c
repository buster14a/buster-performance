// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// A raw relocation drain inside a short function can freeze its prologue.
#include "before.c"
#include "between.c"
#include "after.c"

static __thread volatile int value;

#define ONCE sum += value;
#define TWO ONCE ONCE
#define FOUR TWO TWO
#define EIGHT FOUR FOUR
#define SIXTEEN EIGHT EIGHT
#define THIRTY_TWO SIXTEEN SIXTEEN
#define SIXTY_FOUR THIRTY_TWO THIRTY_TWO
#define HUNDRED_TWENTY_EIGHT SIXTY_FOUR SIXTY_FOUR
#define TWO_FIFTY_SIX HUNDRED_TWENTY_EIGHT HUNDRED_TWENTY_EIGHT

static int tail(int x)
{
    int sum = x;
    EIGHT TWO
    return sum;
}

static int head(int x)
{
    int sum = x;
    TWO_FIFTY_SIX HUNDRED_TWENTY_EIGHT SIXTY_FOUR THIRTY_TWO SIXTEEN EIGHT FOUR
    return sum;
}

int main(void)
{
    value = 2;
    return head(0) != 1016 || tail(1) != 21;
}
