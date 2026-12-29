// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin. See LICENSE and LICENSING.md.
int f(void) {
    int x = 10;
    {
        auto x = ({
            for (int x = 0; x < 1; x += 1)
#if BUSTER_CASE == 1 || BUSTER_CASE == 2
                if (1) { x += 1; }
#elif BUSTER_CASE == 3 || BUSTER_CASE == 4
                if (1) { ++x; } else { ++x; }
#elif BUSTER_CASE == 5 || BUSTER_CASE == 6
                while (0) { ++x; }
#elif BUSTER_CASE == 7 || BUSTER_CASE == 8
                for (int j = 0; j < 1; ++j) { ++x; }
#elif BUSTER_CASE == 9 || BUSTER_CASE == 10
                switch (x) { case 0: ++x; }
#elif BUSTER_CASE == 11 || BUSTER_CASE == 12
                { ++x; }
#else
#error "define BUSTER_CASE from 1 to 12"
#endif
#if BUSTER_CASE % 2 == 1
            _Generic(1, int: 2, double: x);
#else
            int y = x;
            y;
#endif
        });
        return x;
    }
}
