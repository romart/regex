

#include <regex.hpp>

#include <iostream>

int main(int argc, const char *argv[]) {

  // const char *pattern = "a(b.b.b)+.*(c|d|e)+a";
  const char *pattern = "a(bb)+.*a";

  Regex regex = compile(pattern);
  VmRegex vmregex = compileVmPre(pattern);
  VmRegex vmregex2 = compileVmPre("a+b+");
  VmRegex vmregex3 = compileVmPre("(a+)(b+)");
  VmRegex vmregex4 = compileVmPre("(a|(b.b)*|c)+");
  vmregex2.Dump(std::cout); std::cout << std::endl;
  vmregex3.Dump(std::cout); std::cout << std::endl;
  vmregex4.Dump(std::cout); std::cout << std::endl;
  vmregex.Dump(std::cout); std::cout << std::endl;
  regex.Dump(std::cout); std::cout << std::endl;

  DFAMatcher dmatcher(regex);
  Matcher matcher(regex);

  constexpr const char* strings[] = {
    "abba",
    "abbbba",
    "abbbbbba",
    "abbbbbbbba",
    "abbbbba",
    "abbba",
    "bbbba",
    "abb",
    "abbca",
    "abbcdea",
    "abbbb",
    "abbbbbb",
    "abbbbbbbb",
    "a",
    ""
  };

  for (auto str : strings) {
    std::cout << " Match string '" << str << "' -> " << (matcher.Match(str) ? "true" : "false") << std::endl;
    std::cout << "DMatch string '" << str << "' -> " << (dmatcher.Match(str) ? "true" : "false") << std::endl;
  }

  return 0;
}


