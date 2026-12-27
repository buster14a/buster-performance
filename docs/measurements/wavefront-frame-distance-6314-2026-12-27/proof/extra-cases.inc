b2x_def(g, B2X_ANY, "frame_end", "i64", "i64",
            "  %1:ptr = alloca size 16 align 8\n  %2:i64 = iconst 16\n  %3:ptr = ptradd %1, %2\n  %4:i64 = ptrtoint %3\n"
            "  %5:i64 = ptrtoint %1\n  %6:i64 = sub %4, %5\n  %7:i64 = xor %0, %6\n  ret %7\n", BUSTER_B2X_ARGS(""));
    b2x_def(g, B2X_ANY, "frame_end_adjacent", "i64", "i64",
            "  %1:ptr = alloca size 8 align 8\n  %2:ptr = alloca size 16 align 8\n  %3:i64 = iconst 16\n  %4:ptr = ptradd %2, %3\n"
            "  %5:i64 = ptrtoint %4\n  %6:i64 = ptrtoint %2\n  %7:i64 = sub %5, %6\n"
            "  store %1, %0 align 8 alias 0\n  %8:i64 = load %1 align 8 alias 0\n  %9:i64 = xor %8, %7\n  ret %9\n", BUSTER_B2X_ARGS(""));
    b2x_def(g, B2X_ANY, "frame_rank", "i64", "i64",
            "  %1:ptr = alloca size 160 align 16\n  %2:ptr = alloca size 8 align 8\n  %3:ptr = alloca size 9 align 16\n"
            "  %4:ptr = alloca size 8 align 8\n  %5:ptr = alloca size 32 align 8\n  %6:ptr = alloca size 8 align 8\n"
            "  %7:i64 = iconst 8\n  %8:ptr = ptradd %1, %7\n  store %8, %0 align 8 alias 0\n  memcpy %3, %8, %7\n"
            "  memcpy %6, %3, %7\n  memcpy %2, %6, %7\n  memcpy %4, %6, %7\n  memcpy %5, %6, %7\n"
            "  %9:i64 = load %2 align 8 alias 0\n  %10:i64 = load %4 align 8 alias 0\n  %11:i64 = load %5 align 8 alias 0\n"
            "  %12:i64 = add %9, %10\n  %13:i64 = xor %12, %11\n  ret %13\n", BUSTER_B2X_ARGS(""));
