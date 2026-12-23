#include "nlohmann/json.hpp"
using nlohmann::json;
std::string f(const std::string& s){ json j=json::parse(s); j["a"]={1,2,3}; j["b"]["c"]=2.5; for(auto& e: j["a"]) e=e.get<int>()+1; return j.dump(2);}
