#!/usr/bin/env python3
# Generates a synthetic C++ program for linker benchmarks: FILES translation units of FUNCS functions each, every unit
# including the standard containers and instantiating a random subset of TEMPLATES class and function templates, so
# that the same COMDAT groups (inline standard-library functions, template instantiations, vtables, typeinfo) appear
# in many objects, as in a real C++ project. Functions call functions of other units, throw and catch exceptions,
# and use virtual classes. main() calls u0::f0(argc - 1) and prints the result; argc == 1 takes no throwing path.
import os
import random
import sys

files = int(sys.argv[1])
funcs = int(sys.argv[2])
templates = int(sys.argv[3])
out = sys.argv[4]
rng = random.Random(4242)
os.makedirs(out, exist_ok=True)

header = ["#pragma once",
          "#include <algorithm>",
          "#include <cstdio>",
          "#include <functional>",
          "#include <map>",
          "#include <memory>",
          "#include <numeric>",
          "#include <stdexcept>",
          "#include <string>",
          "#include <unordered_map>",
          "#include <vector>",
          "namespace synth {",
          "struct Shape { virtual ~Shape() = default; virtual long area(long x) const = 0; virtual std::string name() const = 0; };",
          "template <int K> struct Record { long a = K; long b = K * 3; std::string label = std::to_string(K);",
          "    bool operator<(const Record& other) const { return a < other.a || (a == other.a && b < other.b); } };",
          "template <int K> struct Box final : Shape {",
          "    long side = K + 1;",
          "    long area(long x) const override { return side * side + x * K; }",
          "    std::string name() const override { return \"box\" + std::to_string(K); } };",
          "template <int K> long fold(const std::vector<Record<K>>& records)",
          "{ return std::accumulate(records.begin(), records.end(), 0L, [](long acc, const Record<K>& r) { return acc + r.a * r.b; }); }",
          "template <int K> long sort_and_sum(std::vector<Record<K>> records)",
          "{ std::sort(records.begin(), records.end()); return fold<K>(records) + (long)records.size(); }",
          "template <int K> long count_words(const std::map<std::string, Record<K>>& table, const std::string& key)",
          "{ auto it = table.find(key); return it == table.end() ? -1 : it->second.a; }",
          "template <int K> long shapes(long x)",
          "{ std::vector<std::unique_ptr<Shape>> list; for (int i = 0; i < (int)(x & 3) + 1; ++i) list.push_back(std::make_unique<Box<K>>());",
          "  long total = 0; for (const auto& s : list) total += s->area(x) + (long)s->name().size(); return total; }",
          "template <int K> long hashed(long x)",
          "{ std::unordered_map<long, std::string> m; for (long i = 0; i < (x & 7) + 2; ++i) m.emplace(i * K, std::to_string(i));",
          "  return (long)m.size() + (long)m[K].size(); }",
          "struct SynthError : std::runtime_error { long code; SynthError(const std::string& what, long c) : std::runtime_error(what), code(c) {} };",
          "}"]
with open(os.path.join(out, "synth.hpp"), "w") as handle:
    handle.write("\n".join(header) + "\n")

def fname(f, i):
    return f"u{f}::f{i}"

for f in range(files):
    lines = ['#include "synth.hpp"']
    decls = set()
    body = []
    for i in range(funcs):
        callees = [(rng.randrange(files), rng.randrange(funcs)) for _ in range(3)]
        for (cf, ci) in callees:
            decls.add((cf, ci))
        ks = [rng.randrange(templates) for _ in range(3)]
        (c0, c1, c2) = callees
        (k0, k1, k2) = ks
        k = rng.randrange(1, 1000)
        body.append(f"""long f{i}(long x)
{{
    if (x <= 0) return 0;
    long acc = x;
    std::vector<synth::Record<{k0}>> records((size_t)(x & 3) + 1);
    acc += synth::sort_and_sum<{k0}>(records);
    if (acc & 1) acc += {fname(*c0)}(x - 1);
    if (acc & 2) acc ^= synth::shapes<{k1}>(acc);
    if (acc & 4) acc += synth::hashed<{k2}>(acc);
    if (acc & 8)
    {{
        std::map<std::string, synth::Record<{k1}>> table;
        table["k{k}"] = synth::Record<{k1}>();
        acc += synth::count_words<{k1}>(table, "k{k}");
    }}
    if (acc == {k * 7 + 12345})
    {{
        try
        {{
            throw synth::SynthError("f{f}_{i}", acc);
        }}
        catch (const synth::SynthError& error)
        {{
            std::printf("%s %ld\\n", error.what(), error.code);
        }}
    }}
    std::function<long(long)> next = [](long v) {{ return {fname(*c1)}(v); }};
    if (acc & 16) acc += next(x - 1);
    return acc + ((acc & 32) ? {fname(*c2)}(x - 1) : 0);
}}
""")
    for (cf, ci) in sorted(decls):
        lines.append(f"namespace u{cf} {{ long f{ci}(long x); }}")
    lines.append(f"namespace u{f} {{")
    lines.extend(body)
    lines.append("}")
    with open(os.path.join(out, f"u{f}.cpp"), "w") as handle:
        handle.write("\n".join(lines) + "\n")

with open(os.path.join(out, "main.cpp"), "w") as handle:
    handle.write('#include "synth.hpp"\nnamespace u0 { long f0(long x); }\nint main(int argc, char** argv)\n{\n    (void)argv;\n    long total = u0::f0(argc - 1) + synth::shapes<1>(2) + synth::hashed<2>(3) + synth::sort_and_sum<3>(std::vector<synth::Record<3>>(4));\n    try\n    {\n        throw synth::SynthError("main", 7);\n    }\n    catch (const std::exception& error)\n    {\n        total += (long)std::string(error.what()).size();\n    }\n    std::printf("%ld\\n", total);\n    return 0;\n}\n')
