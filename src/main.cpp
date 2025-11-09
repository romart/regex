

#include <regex.hpp>

#include <iostream>

int main(int argc, const char *argv[]) {

  // const char *pattern = "a(b.b.b)+.*(c|d|e)+a";
  // const char *pattern = "a(bb)+.*a";
  const char *pattern = "a?";

  Regex regex = compile(pattern);
  VmRegex vmregex = compileVmPre(pattern);
  // VmRegex vmregex2 = compileVmPre("a+b+");
  // VmRegex vmregex3 = compileVmPre("(a+)(b+)");
  // VmRegex vmregex4 = compileVmPre("(a|(b.b)*|c)+");
  // vmregex2.Dump(std::cout); std::cout << std::endl;
  // vmregex3.Dump(std::cout); std::cout << std::endl;
  // vmregex4.Dump(std::cout); std::cout << std::endl;
  vmregex.Dump(std::cout); std::cout << std::endl;
  // regex.Dump(std::cout); std::cout << std::endl;

  DFAMatcher dmatcher(regex);
  Matcher matcher(regex);
  VmMatcher vmmatcher(vmregex);

  constexpr const char* strings[] = {
    "ba"
    // "abba",
    // "abbbba",
    // "abbbbbba",
    // "abbbbbbbba",
    // "abbbbba",
    // "abbba",
    // "bbbba",
    // "abb",
    // "abbca",
    // "abbcdea",
    // "abbbb",
    // "abbbbbb",
    // "abbbbbbbb",
    // "a",
    // ""
  };

  for (auto str : strings) {
    std::cout << "  Match string '" << str << "' -> " << (matcher.Match(str) ? "true" : "false") << std::endl;
    std::cout << " DMatch string '" << str << "' -> " << (dmatcher.Match(str) ? "true" : "false") << std::endl;
    std::cout << "VmMatch string '" << str << "' -> " << (vmmatcher.Match(str) ? "true" : "false") << std::endl;
    for (size_t i = 0; i < vmmatcher.CGroups().size(); ++i) {
      auto& cg = vmmatcher.CGroups()[i];
      if (cg.begin < cg.end) {
        std::cout << "  CG[" << i << "] -> {" << cg.begin << ", " << cg.end << "}: '";
        for (uint32_t i = cg.begin; i < cg.end; ++i) {
          std::cout << str[i];
        }
        std::cout << "'" << std::endl;
      }
    }
    // std::cout << "
  }

  return 0;
}


