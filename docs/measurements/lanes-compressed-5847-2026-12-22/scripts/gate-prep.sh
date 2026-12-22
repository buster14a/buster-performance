#!/bin/bash
# The gate's inputs without compressed sections beside `self` and `sqlite`: `hello` (one lane), and `cpp`, C++ units of
# many COMDAT sections with -g and -ffunction-sections, the most section headers a byte of object (one lane reads them).
set -u
D=$HOME/buster-fast-bench/5847-claude
cd $D || exit 1
mkdir -p inputs/hello/none inputs/cpp/none
printf '#include <stdio.h>\nint main(void)\n{\n    puts("hello");\n    return 0;\n}\n' > inputs/hello/hello.c
/usr/bin/clang -O2 -c inputs/hello/hello.c -o inputs/hello/none/hello.o || exit 1
cat > inputs/cpp/unit.cc <<'C'
#include <algorithm>
#include <functional>
#include <map>
#include <regex>
#include <string>
#include <vector>
template <int N> struct Tag { int value = N; };
template <int N> int work(const std::string& text)
{
    std::map<std::string, std::vector<Tag<N>>> found;
    std::regex word("[a-z]+" + std::to_string(N));
    for (std::sregex_iterator at(text.begin(), text.end(), word), end; at != end; ++at)
    {
        found[at->str()].push_back(Tag<N>{});
    }
    std::function<int(int)> add = [&](int x) { return x + (int)found.size() + N; };
    return add(N);
}
int CAT(const std::string& text) { return work<UNIT * 4>(text) + work<UNIT * 4 + 1>(text) + work<UNIT * 4 + 2>(text) + work<UNIT * 4 + 3>(text); }
C
echo '#include <string>' > inputs/cpp/main.cc
for i in $(seq 1 12); do echo "int unit$i(const std::string&);"; done >> inputs/cpp/main.cc
{ echo 'int main() { int s = 0;'; for i in $(seq 1 12); do echo "s += unit$i(\"abc1\");"; done; echo 'return s == 0; }'; } >> inputs/cpp/main.cc
for i in $(seq 1 12); do /usr/bin/clang++ -O1 ${CPP_DEBUG--g} -ffunction-sections -fdata-sections -DUNIT=$i -DCAT=unit$i -c inputs/cpp/unit.cc -o inputs/cpp/none/unit$i.o & done
/usr/bin/clang++ -O1 -c inputs/cpp/main.cc -o inputs/cpp/none/main.o; wait
du -sb inputs/cpp/none inputs/hello/none
for o in inputs/cpp/none/unit1.o; do readelf -h $o | grep 'Number of section'; stat -c %s $o; done
mk()
{
    local name=$1 driver=$2; shift 2
    eval "local a=($(/usr/bin/$driver -### "$@" -o OUTPUT 2>&1 | tail -1))"
    printf '%s\n' "${a[@]:1}" | sed "s#inputs/$name/none/#inputs/$name/VARIANT/#" > results/link-$name.args
}
mk hello clang inputs/hello/none/hello.o
mk cpp clang++ inputs/cpp/none/*.o
