// SPDX-License-Identifier: Apache-2.0 WITH LLVM-exception
// Copyright (c) 2026 David Gonzalez Martin.
// Included by the B2 execution test's case generator in an isolated copy.
// Write every object before reading any. Each object has a different byte,
// and reads of both the base and the last byte contribute to the answer.
static uint32_t frame_draw(uint32_t* seed)
{
    *seed = *seed * UINT32_C(1664525) + UINT32_C(1013904223);
    return *seed >> 8;
}

static void frame_cases(B2xGen* g)
{
    static const uint32_t counts[] = {
        1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17,
        23, 24, 31, 32, 33, 47, 48, 49, 63, 64, 65, 95, 96, 97,
        127, 128, 129, 191, 192, 193, 239, 240, 241, 255, 256, 257, 321,
    };
    static const uint32_t sizes[] = {
        1, 2, 3, 4, 7, 8, 9, 12, 15, 16, 17, 23, 24, 32, 48, 64, 79, 80, 95, 96, 111, 112, 127, 128, 129, 160, 257,
    };
    uint32_t seed = 6314;
    g->isa = NULL;
    g->most = 0;
    const uint32_t first = g->count;
    b2x_put(g, "fn @frame_leaf(i64) -> i64 [auto] {\nbb0:\n  %%0:i64 = param 0\n  %%1:i64 = not %%0\n  ret %%1\n}\n");
    for (uint32_t t = 0; t < sizeof(counts) / sizeof(counts[0]); t += 1)
    {
        for (uint32_t shape = 0; shape < 5; shape += 1)
        {
            const uint32_t n = counts[t];
            char name[64];
            snprintf(name, sizeof(name), "frame_%u_%u", n, shape);
            b2x_def(g, B2X_FEW, name, "i64", "i64", "", BUSTER_B2X_ARGS(""));
            g->used -= 2; // closing brace and newline
            uint32_t size[321];
            for (uint32_t i = 0; i < n; i += 1)
            {
                const uint32_t pick = frame_draw(&seed) % (sizeof(sizes) / sizeof(sizes[0]));
                size[i] = shape < 2 ? (i == 0 ? 160 : 8) : shape == 2 ? 8 + (i % 2) * 8 : sizes[pick];
                const uint32_t align = shape == 0 ? 8 : shape == 1 ? 16 : 1u << (frame_draw(&seed) % 5);
                b2x_put(g, "  %%%u:ptr = alloca size %u align %u\n", 1 + i, size[i], align);
                if (shape == 4 && (i % 3) == 1)
                {
                    b2x_put(g, "  %%%u:ptr = alloca size 72 align 16\n", i + 501);
                }
            }
            if (shape == 3)
            {
                b2x_put(g, "  %%900:i64 = iconst 48\n  %%901:ptr = alloca dyn %%900 size 0 align 16\n  store %%901, %%0 align 8 alias 0\n");
            }
            b2x_put(g, "  %%999:i8 = trunc %%0\n");
            for (uint32_t i = 0; i < n; i += 1)
            {
                const uint32_t j = 1000 + 10 * i;
                b2x_put(g, "  %%%u:i8 = iconst %u\n  %%%u:i8 = xor %%999, %%%u\n  store %%%u, %%%u align 1 alias 0\n",
                        j, i & 255, j + 1, j, i + 1, j + 1);
                b2x_put(g, "  %%%u:i64 = iconst %u\n  %%%u:ptr = ptradd %%%u, %%%u\n  store %%%u, %%%u align 1 alias 0\n",
                        j + 2, size[i] - 1, j + 3, i + 1, j + 2, j + 3, j + 1);
            }
            uint32_t prev = 0;
            for (uint32_t i = 0; i < n; i += 1)
            {
                const uint32_t j = 5000 + 10 * i;
                const uint32_t k = n - i - 1;
                b2x_put(g, "  %%%u:i8 = load %%%u align 1 alias 0\n  %%%u:i8 = load %%%u align 1 alias 0\n",
                        j, k + 1, j + 1, 1003 + 10 * k);
                b2x_put(g, "  %%%u:i64 = zext %%%u\n  %%%u:i64 = zext %%%u\n  %%%u:i64 = add %%%u, %%%u\n  %%%u:i64 = xor %%%u, %%%u\n",
                        j + 2, j, j + 3, j + 1, j + 4, prev, j + 2, j + 5, j + 4, j + 3);
                prev = j + 5;
                if (i == n / 2)
                {
                    b2x_put(g, "  %%%u:i64 = call @frame_leaf(%%%u)\n", j + 6, prev);
                    prev = j + 6;
                }
            }
            for (uint32_t r = 0; r < 8; r += 1)
            {
                const uint32_t j = 9000 + 3 * r;
                const uint32_t k = r < 2 ? n : (n >= 256 && r < 6) ? 256 : 1 + frame_draw(&seed) % n;
                b2x_put(g, "  %%%u:i8 = load %%%u align 1 alias 0\n  %%%u:i64 = zext %%%u\n  %%%u:i64 = add %%%u, %%%u\n",
                        j, k, j + 1, j, j + 2, prev, j + 1);
                prev = j + 2;
            }
            b2x_put(g, "  ret %%%u\n}\n", prev);
        }
    }
    fprintf(stderr, "Added %u generated cases before twins, starting at %u\n", g->count - first, first);
}
