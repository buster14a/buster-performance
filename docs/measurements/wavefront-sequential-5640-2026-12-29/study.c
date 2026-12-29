// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "read.h"
#include "replay.h"
#include "sign.h"
#include "model.h"

int main(void)
{
    archive();
    controls();
    Pool fit = pool("fit");
    Plan chosen = search(&fit);
    analyze(chosen);
    printf("choice %d %d %d %.1f\n", chosen.copies, chosen.rounds, chosen.cap, chosen.rho);
    return 0;
}
