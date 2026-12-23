#include <vector>
#include <string>
#include <map>
#include <unordered_map>
#include <algorithm>
#include <memory>
#include <functional>
struct R{int a; std::string n; double w;};
static std::unordered_map<std::string,std::vector<R>> idx;
int f(const std::vector<R>& v){ std::map<int,std::string> m; for(auto& r: v){ m[r.a]=r.n; idx[r.n].push_back(r);} std::vector<R> c(v); std::sort(c.begin(),c.end(),[](const R&a,const R&b){return a.w<b.w;}); auto p=std::make_unique<R>(c.front()); std::function<int(int)> g=[&](int x){return x+p->a;}; return g((int)m.size()); }
