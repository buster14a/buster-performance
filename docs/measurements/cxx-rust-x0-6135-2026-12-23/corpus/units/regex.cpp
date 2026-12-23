#include <regex>
#include <string>
bool f(const std::string& s){ static const std::regex r("([a-z]+)-(\\d+)"); std::smatch m; return std::regex_match(s,m,r) && m[1].length()>2; }
