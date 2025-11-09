#include <gtest/gtest.h>
#include <regex.hpp>

template <class R_, class M_>
struct Pair { using R = R_; using M = M_; };

template <class RM>
struct MatcherTyped : ::testing::Test {
  using R = typename RM::R;
  using M = typename RM::M;
};

template <typename R>
R Compile(const char* pattern);

template <>
Regex Compile<Regex>(const char* pattern) {
  return compile(pattern);
}

template <>
VmRegex Compile<VmRegex>(const char* pattern) {
  return compileVmPre(pattern);
}

using ImplTypes = ::testing::Types<Pair<Regex, Matcher>, Pair<Regex, DFAMatcher>, Pair<VmRegex, VmMatcher>>;
TYPED_TEST_SUITE(MatcherTyped, ImplTypes);

TYPED_TEST(MatcherTyped, Simple) {
  using R = typename TestFixture::R;
  using M = typename TestFixture::M;

  const char *pattern = "a";

  R regex = Compile<R>(pattern);
  M matcher(regex);

  EXPECT_FALSE(matcher.Match(""));
  EXPECT_TRUE(matcher.Match("a"));
  EXPECT_FALSE(matcher.Match("b"));
  EXPECT_FALSE(matcher.Match("ab"));
  EXPECT_FALSE(matcher.Match("ba"));
}

TYPED_TEST(MatcherTyped, SimpleQuest) {
  using R = typename TestFixture::R;
  using M = typename TestFixture::M;

  const char *pattern = "a?";

  R regex = Compile<R>(pattern);
  M matcher(regex);

  EXPECT_TRUE(matcher.Match(""));
  EXPECT_TRUE(matcher.Match("a"));
  EXPECT_FALSE(matcher.Match("b"));
  EXPECT_FALSE(matcher.Match("ab"));
  EXPECT_FALSE(matcher.Match("ba"));
}

TYPED_TEST(MatcherTyped, SimpleStar) {
  using R = typename TestFixture::R;
  using M = typename TestFixture::M;

  const char *pattern = "a*";

  R regex = Compile<R>(pattern);
  M matcher(regex);

  EXPECT_TRUE(matcher.Match(""));
  EXPECT_TRUE(matcher.Match("a"));
  EXPECT_TRUE(matcher.Match("aa"));
  EXPECT_TRUE(matcher.Match("aaaa"));
  EXPECT_FALSE(matcher.Match("b"));
  EXPECT_FALSE(matcher.Match("ab"));
  EXPECT_FALSE(matcher.Match("ba"));
  EXPECT_FALSE(matcher.Match("aaaab"));
  EXPECT_FALSE(matcher.Match("baaaa"));
}

TYPED_TEST(MatcherTyped, SimplePlus) {
  using R = typename TestFixture::R;
  using M = typename TestFixture::M;

  const char *pattern = "a+";

  R regex = Compile<R>(pattern);
  M matcher(regex);

  EXPECT_FALSE(matcher.Match(""));
  EXPECT_TRUE(matcher.Match("a"));
  EXPECT_TRUE(matcher.Match("aa"));
  EXPECT_TRUE(matcher.Match("aaaa"));
  EXPECT_FALSE(matcher.Match("b"));
  EXPECT_FALSE(matcher.Match("ab"));
  EXPECT_FALSE(matcher.Match("ba"));
  EXPECT_FALSE(matcher.Match("aaaab"));
  EXPECT_FALSE(matcher.Match("baaaa"));
}

TYPED_TEST(MatcherTyped, SimpleGroup) {
  using R = typename TestFixture::R;
  using M = typename TestFixture::M;

  const char *pattern = "(ab)+";

  R regex = Compile<R>(pattern);
  M matcher(regex);

  EXPECT_FALSE(matcher.Match(""));
  EXPECT_FALSE(matcher.Match("a"));
  EXPECT_FALSE(matcher.Match("aa"));
  EXPECT_FALSE(matcher.Match("aaaa"));
  EXPECT_FALSE(matcher.Match("b"));
  EXPECT_TRUE(matcher.Match("ab"));
  EXPECT_TRUE(matcher.Match("ababababab"));
  EXPECT_FALSE(matcher.Match("abababababb"));
  EXPECT_FALSE(matcher.Match("abababababa"));
  EXPECT_FALSE(matcher.Match("ba"));
  EXPECT_FALSE(matcher.Match("aaaab"));
  EXPECT_FALSE(matcher.Match("baaaa"));
}

TYPED_TEST(MatcherTyped, CoxAdvGroup) {
  using R = typename TestFixture::R;
  using M = typename TestFixture::M;

  const char *pattern = "a(bb)+.*a";

  R regex = Compile<R>(pattern);
  M matcher(regex);

  EXPECT_FALSE(matcher.Match(""));
  EXPECT_FALSE(matcher.Match("a"));
  EXPECT_FALSE(matcher.Match("aa"));
  EXPECT_FALSE(matcher.Match("aaaa"));
  EXPECT_FALSE(matcher.Match("b"));
  EXPECT_FALSE(matcher.Match("ab"));
  EXPECT_TRUE(matcher.Match("abba"));
  EXPECT_TRUE(matcher.Match("abbba"));
  EXPECT_TRUE(matcher.Match("abbbbbbcdea"));
  EXPECT_TRUE(matcher.Match("abbbbbbbcdea"));
  EXPECT_FALSE(matcher.Match("abbbbbbbcde"));
  EXPECT_FALSE(matcher.Match("abababababa"));
  EXPECT_FALSE(matcher.Match("ba"));
  EXPECT_FALSE(matcher.Match("aaaab"));
  EXPECT_FALSE(matcher.Match("baaaa"));
}

TYPED_TEST(MatcherTyped, ComplexGroup) {
  using R = typename TestFixture::R;
  using M = typename TestFixture::M;

  const char *pattern = "a?(bb)*c?d.*a";

  R regex = Compile<R>(pattern);

  // regex.Dump(std::cout); std::cout << std::endl;

  M matcher(regex);

  EXPECT_FALSE(matcher.Match(""));
  EXPECT_FALSE(matcher.Match("a"));
  EXPECT_FALSE(matcher.Match("aa"));
  EXPECT_FALSE(matcher.Match("aaaa"));
  EXPECT_FALSE(matcher.Match("b"));
  EXPECT_FALSE(matcher.Match("ab"));
  EXPECT_FALSE(matcher.Match("ad"));
  EXPECT_TRUE(matcher.Match("ada"));
  EXPECT_TRUE(matcher.Match("abbda"));
  EXPECT_TRUE(matcher.Match("abbdba"));
  EXPECT_TRUE(matcher.Match("abbbbbbcdea"));
  EXPECT_FALSE(matcher.Match("abbbbbbbcdea"));
  EXPECT_FALSE(matcher.Match("abbbbbbbcde"));
  EXPECT_TRUE(matcher.Match("abbbbbbbbcdea"));
  EXPECT_FALSE(matcher.Match("abababababa"));
  EXPECT_TRUE(matcher.Match("da"));
  EXPECT_TRUE(matcher.Match("daa"));
  EXPECT_TRUE(matcher.Match("bbbbcddddddddddddddaaaaaaaaaa"));
  EXPECT_TRUE(matcher.Match("abbbbcddddddddddddddaaaaaaaaaa"));
  EXPECT_TRUE(matcher.Match("abbbbbbbbbbbbbbbbcddddddddddddddccca"));
}

