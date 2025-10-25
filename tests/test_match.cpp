#include <gtest/gtest.h>
#include <regex.hpp>


TEST(Match, Simple) {
  const char *pattern = "a";

  Regex regex = compile(pattern);
  Matcher matcher(regex);

  EXPECT_FALSE(matcher.Match(""));
  EXPECT_TRUE(matcher.Match("a"));
  EXPECT_FALSE(matcher.Match("b"));
  EXPECT_FALSE(matcher.Match("ab"));
  EXPECT_FALSE(matcher.Match("ba"));
}

TEST(Match, SimpleQuest) {
  const char *pattern = "a?";

  Regex regex = compile(pattern);
  Matcher matcher(regex);

  EXPECT_TRUE(matcher.Match(""));
  EXPECT_TRUE(matcher.Match("a"));
  EXPECT_FALSE(matcher.Match("b"));
  EXPECT_FALSE(matcher.Match("ab"));
  EXPECT_FALSE(matcher.Match("ba"));
}

TEST(Match, SimpleStar) {
  const char *pattern = "a*";

  Regex regex = compile(pattern);
  Matcher matcher(regex);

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

TEST(Match, SimplePlus) {
  const char *pattern = "a+";

  Regex regex = compile(pattern);
  Matcher matcher(regex);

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

TEST(Match, SimpleGroup) {
  const char *pattern = "(ab)+";

  Regex regex = compile(pattern);
  Matcher matcher(regex);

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

TEST(Match, CoxAdvGroup) {
  const char *pattern = "a(bb)+.*a";

  Regex regex = compile(pattern);
  Matcher matcher(regex);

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

TEST(Match, ComplexGroup) {
  const char *pattern = "a?(bb)*c?d.*a";

  Regex regex = compile(pattern);
  Matcher matcher(regex);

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
  EXPECT_TRUE(matcher.Match("bbbbcddddddddddddddaaaaaaaaaa"));
  EXPECT_TRUE(matcher.Match("abbbbcddddddddddddddaaaaaaaaaa"));
  EXPECT_TRUE(matcher.Match("abbbbbbbbbbbbbbbbcddddddddddddddccca"));
}
