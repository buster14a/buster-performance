// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
#include "read.h"
#include "replay.h"
#include "sign.h"
#include "model.h"
#include "holds.h"
#include "uncertainty.h"
#include "tests.h"
#include "layout.h"
#include "price.h"

int main(void)
{
    fixtures();
    archive();
    controls();
    Pool fit = pool("fit");
    Plan chosen = search(&fit);
    analyze(chosen);
    schedule();
    placements();
    known();
    Pool reserve = pool("reserve");
    stress(&reserve);
    censoring();
    intervals(&reserve);
    simulations();
    price_check();
    printf("choice %d %d %d %.1f\n", chosen.copies, chosen.rounds, chosen.cap, chosen.rho);
    return 0;
}
