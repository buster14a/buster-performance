import sys
n = int(sys.argv[1])
print("enum E {" + ",".join(f"E{i}={32 * i}" for i in range(n)) + "};")
print("int f(enum E x) { switch (x) {")
for i in range(n):
    print(f"case E{i}: return {i};")
print("} return -1; }")
