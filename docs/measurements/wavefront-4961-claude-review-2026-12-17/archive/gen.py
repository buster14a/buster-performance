# Writes 1,336 small C units (u0000.c ... u1335.c) into the current directory.
import random
random.seed(5228)
for i in range(1336):
    n = random.randint(1,4)
    with open(f"u{i:04d}.c","w") as f:
        f.write("#include <stddef.h>\n")
        for j in range(n):
            f.write(f"int fn_{i}_{j}(const char *s, size_t n)\n{{\n    int h = {i * 31 + j};\n    for (size_t k = 0; k < n; k++)\n    {{\n        h = h * 33 + s[k];\n        if (h < 0) h = -h;\n    }}\n    return h;\n}}\n")
        f.write(f"static int helper_{i}(int x) {{ return x * {i + 3}; }}\nint use_{i}(int x) {{ return helper_{i}(x) + fn_{i}_0(\"abc\", 3); }}\n")
