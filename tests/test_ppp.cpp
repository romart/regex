
#include <gtest/gtest.h>

#include <regex.hpp>
#include <iostream>

TEST(Preprocessing, Empty) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("", raw).Process();

  auto& tokens = raw.Tokens();

  EXPECT_TRUE(raw.Check());
  EXPECT_EQ(tokens.size(), 1);
  EXPECT_EQ(tokens[0], TK_EOF);
}

TEST(Preprocessing, Simple) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("a", raw).Process();

  auto& tokens = raw.Tokens();

  EXPECT_TRUE(raw.Check());
  EXPECT_EQ(tokens.size(), 2);
  EXPECT_EQ(tokens[0], 'a');
  EXPECT_EQ(tokens[1], TK_EOF);
}

TEST(Preprocessing, AB) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("ab", raw).Process();

  auto& tokens = raw.Tokens();

  EXPECT_TRUE(raw.Check());
  EXPECT_EQ(tokens.size(), 4);
  EXPECT_EQ(tokens[0], 'a');
  EXPECT_EQ(tokens[1], TK_CONCAT);
  EXPECT_EQ(tokens[2], 'b');
  EXPECT_EQ(tokens[3], TK_EOF);
}

TEST(Preprocessing, A_B) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("a|b", raw).Process();

  auto& tokens = raw.Tokens();

  EXPECT_TRUE(raw.Check());
  EXPECT_EQ(tokens.size(), 4);
  EXPECT_EQ(tokens[0], 'a');
  EXPECT_EQ(tokens[1], TK_OR);
  EXPECT_EQ(tokens[2], 'b');
  EXPECT_EQ(tokens[3], TK_EOF);
}

TEST(Preprocessing, A_B_C) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("a|b|c", raw).Process();

  auto& tokens = raw.Tokens();

  EXPECT_TRUE(raw.Check());
  EXPECT_EQ(tokens.size(), 6);
  EXPECT_EQ(tokens[0], 'a');
  EXPECT_EQ(tokens[1], TK_OR);
  EXPECT_EQ(tokens[2], 'b');
  EXPECT_EQ(tokens[3], TK_OR);
  EXPECT_EQ(tokens[4], 'c');
  EXPECT_EQ(tokens[5], TK_EOF);
}


TEST(Preprocessing, PARENS_A_B) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("(a|b)", raw).Process();

  auto& tokens = raw.Tokens();

  EXPECT_TRUE(raw.Check());
  EXPECT_EQ(tokens.size(), 6);
  EXPECT_EQ(tokens[0], TK_LPAREN);
  EXPECT_EQ(tokens[1], 'a');
  EXPECT_EQ(tokens[2], TK_OR);
  EXPECT_EQ(tokens[3], 'b');
  EXPECT_EQ(tokens[4], TK_RPAREN);
  EXPECT_EQ(tokens[5], TK_EOF);
}

TEST(Preprocessing, APlusBPlus) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("a+b+", raw).Process();

  auto& tokens = raw.Tokens();

  EXPECT_TRUE(raw.Check());
  EXPECT_EQ(tokens.size(), 6);
  EXPECT_EQ(tokens[0], 'a');
  EXPECT_EQ(tokens[1], TK_PLUS);
  EXPECT_EQ(tokens[2], TK_CONCAT);
  EXPECT_EQ(tokens[3], 'b');
  EXPECT_EQ(tokens[4], TK_PLUS);
  EXPECT_EQ(tokens[5], TK_EOF);
}

TEST(Preprocessing, APlusBPlusParen) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("(a+)(b+)", raw).Process();

  auto& tokens = raw.Tokens();

  EXPECT_TRUE(raw.Check());
  EXPECT_EQ(tokens.size(), 10);
  EXPECT_EQ(tokens[0], TK_LPAREN);
  EXPECT_EQ(tokens[1], 'a');
  EXPECT_EQ(tokens[2], TK_PLUS);
  EXPECT_EQ(tokens[3], TK_RPAREN);
  EXPECT_EQ(tokens[4], TK_CONCAT);
  EXPECT_EQ(tokens[5], TK_LPAREN);
  EXPECT_EQ(tokens[6], 'b');
  EXPECT_EQ(tokens[7], TK_PLUS);
  EXPECT_EQ(tokens[8], TK_RPAREN);
  EXPECT_EQ(tokens[9], TK_EOF);
}

TEST(Preprocessing, PARENS_A_B_Closure) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("(a|b)*", raw).Process();

  auto& tokens = raw.Tokens();

  EXPECT_TRUE(raw.Check());
  EXPECT_EQ(tokens.size(), 7);
  EXPECT_EQ(tokens[0], TK_LPAREN);
  EXPECT_EQ(tokens[1], 'a');
  EXPECT_EQ(tokens[2], TK_OR);
  EXPECT_EQ(tokens[3], 'b');
  EXPECT_EQ(tokens[4], TK_RPAREN);
  EXPECT_EQ(tokens[5], TK_STAR);
  EXPECT_EQ(tokens[6], TK_EOF);
}

TEST(Preprocessing, PARENS_A_Escaped_Closure) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("(a|\\*)*", raw).Process();

  auto& tokens = raw.Tokens();

  EXPECT_TRUE(raw.Check());
  EXPECT_EQ(tokens.size(), 7);
  EXPECT_EQ(tokens[0], TK_LPAREN);
  EXPECT_EQ(tokens[1], 'a');
  EXPECT_EQ(tokens[2], TK_OR);
  EXPECT_EQ(tokens[3], '*');
  EXPECT_EQ(tokens[4], TK_RPAREN);
  EXPECT_EQ(tokens[5], TK_STAR);
  EXPECT_EQ(tokens[6], TK_EOF);
}

TEST(Preprocessing, KTPaperExample) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("a(b|c)*d", raw).Process();

  auto& tokens = raw.Tokens();

  EXPECT_TRUE(raw.Check());
  EXPECT_EQ(tokens.size(), 11);
  EXPECT_EQ(tokens[0], 'a');
  EXPECT_EQ(tokens[1], TK_CONCAT);
  EXPECT_EQ(tokens[2], TK_LPAREN);
  EXPECT_EQ(tokens[3], 'b');
  EXPECT_EQ(tokens[4], TK_OR);
  EXPECT_EQ(tokens[5], 'c');
  EXPECT_EQ(tokens[6], TK_RPAREN);
  EXPECT_EQ(tokens[7], TK_STAR);
  EXPECT_EQ(tokens[8], TK_CONCAT);
  EXPECT_EQ(tokens[9], 'd');
  EXPECT_EQ(tokens[10], TK_EOF);
}

TEST(Preprocessing, KTCoxExample) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("a(bb)+a", raw).Process();

  auto& tokens = raw.Tokens();

  EXPECT_TRUE(raw.Check());
  EXPECT_EQ(tokens.size(), 11);
  EXPECT_EQ(tokens[0], 'a');
  EXPECT_EQ(tokens[1], TK_CONCAT);
  EXPECT_EQ(tokens[2], TK_LPAREN);
  EXPECT_EQ(tokens[3], 'b');
  EXPECT_EQ(tokens[4], TK_CONCAT);
  EXPECT_EQ(tokens[5], 'b');
  EXPECT_EQ(tokens[6], TK_RPAREN);
  EXPECT_EQ(tokens[7], TK_PLUS);
  EXPECT_EQ(tokens[8], TK_CONCAT);
  EXPECT_EQ(tokens[9], 'a');
  EXPECT_EQ(tokens[10], TK_EOF);
}

TEST(Preprocessing, KTCox2Example) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("a(bb)+.*a", raw).Process();

  auto& tokens = raw.Tokens();

  EXPECT_TRUE(raw.Check());
  EXPECT_EQ(tokens.size(), 14);
  EXPECT_EQ(tokens[0], 'a');
  EXPECT_EQ(tokens[1], TK_CONCAT);
  EXPECT_EQ(tokens[2], TK_LPAREN);
  EXPECT_EQ(tokens[3], 'b');
  EXPECT_EQ(tokens[4], TK_CONCAT);
  EXPECT_EQ(tokens[5], 'b');
  EXPECT_EQ(tokens[6], TK_RPAREN);
  EXPECT_EQ(tokens[7], TK_PLUS);
  EXPECT_EQ(tokens[8], TK_CONCAT);
  EXPECT_EQ(tokens[9], TK_DOT);
  EXPECT_EQ(tokens[10], TK_STAR);
  EXPECT_EQ(tokens[11], TK_CONCAT);
  EXPECT_EQ(tokens[12], 'a');
  EXPECT_EQ(tokens[13], TK_EOF);
}

TEST(Preprocessing, Complex1) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("a((b|c*)+|d)?e", raw).Process();

  auto& tokens = raw.Tokens();

  EXPECT_TRUE(raw.Check());
  EXPECT_EQ(tokens.size(), 17);
  EXPECT_EQ(tokens[0], 'a');
  EXPECT_EQ(tokens[1], TK_CONCAT);
  EXPECT_EQ(tokens[2], TK_LPAREN);
  EXPECT_EQ(tokens[3], TK_LPAREN);
  EXPECT_EQ(tokens[4], 'b');
  EXPECT_EQ(tokens[5], TK_OR);
  EXPECT_EQ(tokens[6], 'c');
  EXPECT_EQ(tokens[7], TK_STAR);
  EXPECT_EQ(tokens[8], TK_RPAREN);
  EXPECT_EQ(tokens[9], TK_PLUS);
  EXPECT_EQ(tokens[10], TK_OR);
  EXPECT_EQ(tokens[11], 'd');
  EXPECT_EQ(tokens[12], TK_RPAREN);
  EXPECT_EQ(tokens[13], TK_QUEST);
  EXPECT_EQ(tokens[14], TK_CONCAT);
  EXPECT_EQ(tokens[15], 'e');
  EXPECT_EQ(tokens[16], TK_EOF);
}

TEST(Preprocessing, Complex2) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("a(b.b.b)+.*(c|d|e)+a", raw).Process();

  auto& tokens = raw.Tokens();

  EXPECT_TRUE(raw.Check());
  EXPECT_EQ(tokens.size(), 29);
  EXPECT_EQ(tokens[0], 'a');
  EXPECT_EQ(tokens[1], TK_CONCAT);
  EXPECT_EQ(tokens[2], TK_LPAREN);
  EXPECT_EQ(tokens[3], 'b');
  EXPECT_EQ(tokens[4], TK_CONCAT);
  EXPECT_EQ(tokens[5], TK_DOT);
  EXPECT_EQ(tokens[6], TK_CONCAT);
  EXPECT_EQ(tokens[7], 'b');
  EXPECT_EQ(tokens[8], TK_CONCAT);
  EXPECT_EQ(tokens[9], TK_DOT);
  EXPECT_EQ(tokens[10], TK_CONCAT);
  EXPECT_EQ(tokens[11], 'b');
  EXPECT_EQ(tokens[12], TK_RPAREN);
  EXPECT_EQ(tokens[13], TK_PLUS);
  EXPECT_EQ(tokens[14], TK_CONCAT);
  EXPECT_EQ(tokens[15], TK_DOT);
  EXPECT_EQ(tokens[16], TK_STAR);
  EXPECT_EQ(tokens[17], TK_CONCAT);
  EXPECT_EQ(tokens[18], TK_LPAREN);
  EXPECT_EQ(tokens[19], 'c');
  EXPECT_EQ(tokens[20], TK_OR);
  EXPECT_EQ(tokens[21], 'd');
  EXPECT_EQ(tokens[22], TK_OR);
  EXPECT_EQ(tokens[23], 'e');
  EXPECT_EQ(tokens[24], TK_RPAREN);
  EXPECT_EQ(tokens[25], TK_PLUS);
  EXPECT_EQ(tokens[26], TK_CONCAT);
  EXPECT_EQ(tokens[27], 'a');
  EXPECT_EQ(tokens[28], TK_EOF);
}


TEST(Preprocessing, RepeatSimple) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("a{2}", raw).Process();

  EXPECT_TRUE(raw.Check());
  EXPECT_EQ(raw.Size(), 4);
  EXPECT_EQ(raw.Get(0), 'a');
  EXPECT_EQ(raw.Get(1), TK_CONCAT);
  EXPECT_EQ(raw.Get(2), 'a');
  EXPECT_EQ(raw.Get(3), TK_EOF);
}

TEST(Preprocessing, RepeatSimpleBound) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("a{2,4}", raw).Process();

  EXPECT_TRUE(raw.Check());
  EXPECT_EQ(raw.Size(), 10);
  EXPECT_EQ(raw.Get(0), 'a');
  EXPECT_EQ(raw.Get(1), TK_CONCAT);
  EXPECT_EQ(raw.Get(2), 'a');
  EXPECT_EQ(raw.Get(3), TK_CONCAT);
  EXPECT_EQ(raw.Get(4), 'a');
  EXPECT_EQ(raw.Get(5), TK_QUEST);
  EXPECT_EQ(raw.Get(6), TK_CONCAT);
  EXPECT_EQ(raw.Get(7), 'a');
  EXPECT_EQ(raw.Get(8), TK_QUEST);
  EXPECT_EQ(raw.Get(9), TK_EOF);
}

TEST(Preprocessing, RepeatSimpleUnbound) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("a{2,}", raw).Process();

  EXPECT_TRUE(raw.Check());
  EXPECT_EQ(raw.Size(), 5);
  EXPECT_EQ(raw.Get(0), 'a');
  EXPECT_EQ(raw.Get(1), TK_CONCAT);
  EXPECT_EQ(raw.Get(2), 'a');
  EXPECT_EQ(raw.Get(3), TK_PLUS);
  EXPECT_EQ(raw.Get(4), TK_EOF);
}

TEST(Preprocessing, RepeatSimpleLimited) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("a{,2}", raw).Process();

  EXPECT_TRUE(raw.Check());
  EXPECT_EQ(raw.Size(), 6);
  EXPECT_EQ(raw.Get(0), 'a');
  EXPECT_EQ(raw.Get(1), TK_QUEST);
  EXPECT_EQ(raw.Get(2), TK_CONCAT);
  EXPECT_EQ(raw.Get(3), 'a');
  EXPECT_EQ(raw.Get(4), TK_QUEST);
  EXPECT_EQ(raw.Get(5), TK_EOF);
}

TEST(Preprocessing, RepeatExprLimited) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("(a|b){1,2}", raw).Process();

  raw.Dump(std::cout); std::cout << std::endl;

  EXPECT_TRUE(raw.Check());
  EXPECT_EQ(raw.Size(), 15);
  EXPECT_EQ(raw.Get(0), TK_LPAREN);
  EXPECT_EQ(raw.Get(1), TK_GLUED_GROUP + 0);
  EXPECT_EQ(raw.Get(2), 'a');
  EXPECT_EQ(raw.Get(3), TK_OR);
  EXPECT_EQ(raw.Get(4), 'b');
  EXPECT_EQ(raw.Get(5), TK_RPAREN);
  EXPECT_EQ(raw.Get(6), TK_CONCAT);
  EXPECT_EQ(raw.Get(7), TK_LPAREN);
  EXPECT_EQ(raw.Get(8), TK_GLUED_GROUP + 0);
  EXPECT_EQ(raw.Get(9), 'a');
  EXPECT_EQ(raw.Get(10), TK_OR);
  EXPECT_EQ(raw.Get(11), 'b');
  EXPECT_EQ(raw.Get(12), TK_RPAREN);
  EXPECT_EQ(raw.Get(13), TK_QUEST);
  EXPECT_EQ(raw.Get(14), TK_EOF);
}

TEST(Preprocessing, ErrorSimple) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("(a", raw).Process();

  auto& tokens = raw.Tokens();

  EXPECT_FALSE(raw.Check());
}
