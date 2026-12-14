#include <cstdio>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>
struct Guard { ~Guard() { std::puts("guard"); } };
int thrower(int x);
static int plain(int x) { return x * 3; }
int caller(int x)
{
    Guard g;
    try { return thrower(x); } catch (const std::runtime_error& e) { std::puts(e.what()); return plain(x); }
}
int main(int argc, char** argv)
{
    std::map<std::string, std::vector<int>> m;
    for (int i = 0; i < argc + 3; i += 1) { m[std::to_string(i)].push_back(caller(i)); }
    std::printf("%zu\n", m.size());
    return 0;
}
