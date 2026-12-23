#include <ranges>
#include <vector>
#include <algorithm>
#include <format>
#include <string>
std::string f(const std::vector<int>& v){ int t=0; for(int x: v | std::views::filter([](int a){return a%2==0;}) | std::views::transform([](int a){return a*a;}) | std::views::take(5)) t+=x; return std::format("{:>8} {:.2f}",t,t*0.5); }
