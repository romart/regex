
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

  TokenSequence rpn(TokenSequence::RPN);
  RPNTransformer(raw, rpn).Transform();
  auto rpns = rpn.Tokens();

  EXPECT_EQ(rpns.size(), 1);
  EXPECT_EQ(rpns[0], TK_EOF);
}

TEST(Preprocessing, Simple) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("a", raw).Process();

  auto& tokens = raw.Tokens();

  EXPECT_TRUE(raw.Check());
  EXPECT_EQ(tokens.size(), 2);
  EXPECT_EQ(tokens[0], 'a');
  EXPECT_EQ(tokens[1], TK_EOF);

  TokenSequence rpn(TokenSequence::RPN);
  RPNTransformer(raw, rpn).Transform();
  auto rpns = rpn.Tokens();

  EXPECT_EQ(rpns.size(), 2);
  EXPECT_EQ(rpns[0], 'a');
  EXPECT_EQ(rpns[1], TK_EOF);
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

  TokenSequence rpn(TokenSequence::RPN);
  RPNTransformer(raw, rpn).Transform();
  auto rpns = rpn.Tokens();

  EXPECT_EQ(rpns.size(), 4);
  EXPECT_EQ(rpns[0], 'a');
  EXPECT_EQ(rpns[1], 'b');
  EXPECT_EQ(rpns[2], TK_CONCAT);
  EXPECT_EQ(rpns[3], TK_EOF);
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

  TokenSequence rpn(TokenSequence::RPN);
  RPNTransformer(raw, rpn).Transform();
  auto rpns = rpn.Tokens();

  EXPECT_EQ(rpns.size(), 4);
  EXPECT_EQ(rpns[0], 'a');
  EXPECT_EQ(rpns[1], 'b');
  EXPECT_EQ(rpns[2], TK_OR);
  EXPECT_EQ(rpns[3], TK_EOF);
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

  TokenSequence rpn(TokenSequence::RPN);
  RPNTransformer(raw, rpn).Transform();
  auto rpns = rpn.Tokens();

  EXPECT_EQ(rpns.size(), 6);
  EXPECT_EQ(rpns[0], 'a');
  EXPECT_EQ(rpns[1], 'b');
  EXPECT_EQ(rpns[2], TK_OR);
  EXPECT_EQ(rpns[3], 'c');
  EXPECT_EQ(rpns[4], TK_OR);
  EXPECT_EQ(rpns[5], TK_EOF);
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

  TokenSequence rpn(TokenSequence::RPN);
  RPNTransformer(raw, rpn).Transform();
  auto rpns = rpn.Tokens();

  EXPECT_EQ(rpns.size(), 4);
  EXPECT_EQ(rpns[0], 'a');
  EXPECT_EQ(rpns[1], 'b');
  EXPECT_EQ(rpns[2], TK_OR);
  EXPECT_EQ(rpns[3], TK_EOF);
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

  TokenSequence rpn(TokenSequence::RPN);
  RPNTransformer(raw, rpn).Transform();
  auto rpns = rpn.Tokens();

  EXPECT_EQ(rpns.size(), 5);
  EXPECT_EQ(rpns[0], 'a');
  EXPECT_EQ(rpns[1], 'b');
  EXPECT_EQ(rpns[2], TK_OR);
  EXPECT_EQ(rpns[3], TK_STAR);
  EXPECT_EQ(rpns[4], TK_EOF);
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

  TokenSequence rpn(TokenSequence::RPN);
  RPNTransformer(raw, rpn).Transform();
  auto rpns = rpn.Tokens();

  EXPECT_EQ(rpns.size(), 5);
  EXPECT_EQ(rpns[0], 'a');
  EXPECT_EQ(rpns[1], '*');
  EXPECT_EQ(rpns[2], TK_OR);
  EXPECT_EQ(rpns[3], TK_STAR);
  EXPECT_EQ(rpns[4], TK_EOF);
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

  TokenSequence rpn(TokenSequence::RPN);
  RPNTransformer(raw, rpn).Transform();
  auto rpns = rpn.Tokens();

  EXPECT_EQ(rpns.size(), 9);
  EXPECT_EQ(rpns[0], 'a');
  EXPECT_EQ(rpns[1], 'b');
  EXPECT_EQ(rpns[2], 'c');
  EXPECT_EQ(rpns[3], TK_OR);
  EXPECT_EQ(rpns[4], TK_STAR);
  EXPECT_EQ(rpns[5], TK_CONCAT);
  EXPECT_EQ(rpns[6], 'd');
  EXPECT_EQ(rpns[7], TK_CONCAT);
  EXPECT_EQ(rpns[8], TK_EOF);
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

  TokenSequence rpn(TokenSequence::RPN);
  RPNTransformer(raw, rpn).Transform();
  auto rpns = rpn.Tokens();

  EXPECT_EQ(rpns.size(), 9);
  EXPECT_EQ(rpns[0], 'a');
  EXPECT_EQ(rpns[1], 'b');
  EXPECT_EQ(rpns[2], 'b');
  EXPECT_EQ(rpns[3], TK_CONCAT);
  EXPECT_EQ(rpns[4], TK_PLUS);
  EXPECT_EQ(rpns[5], TK_CONCAT);
  EXPECT_EQ(rpns[6], 'a');
  EXPECT_EQ(rpns[7], TK_CONCAT);
  EXPECT_EQ(rpns[8], TK_EOF);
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

  TokenSequence rpn(TokenSequence::RPN);
  RPNTransformer(raw, rpn).Transform();
  auto& rpns = rpn.Tokens();

  EXPECT_EQ(rpns.size(), 12);
  EXPECT_EQ(rpns[0], 'a');
  EXPECT_EQ(rpns[1], 'b');
  EXPECT_EQ(rpns[2], 'b');
  EXPECT_EQ(rpns[3], TK_CONCAT);
  EXPECT_EQ(rpns[4], TK_PLUS);
  EXPECT_EQ(rpns[5], TK_CONCAT);
  EXPECT_EQ(rpns[6], TK_DOT);
  EXPECT_EQ(rpns[7], TK_STAR);
  EXPECT_EQ(rpns[8], TK_CONCAT);
  EXPECT_EQ(rpns[9], 'a');
  EXPECT_EQ(rpns[10], TK_CONCAT);
  EXPECT_EQ(rpns[11], TK_EOF);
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

  TokenSequence rpn(TokenSequence::RPN);
  RPNTransformer(raw, rpn).Transform();
  auto rpns = rpn.Tokens();

  EXPECT_EQ(rpns.size(), 13);
  EXPECT_EQ(rpns[0], 'a');
  EXPECT_EQ(rpns[1], 'b');
  EXPECT_EQ(rpns[2], 'c');
  EXPECT_EQ(rpns[3], TK_STAR);
  EXPECT_EQ(rpns[4], TK_OR);
  EXPECT_EQ(rpns[5], TK_PLUS);
  EXPECT_EQ(rpns[6], 'd');
  EXPECT_EQ(rpns[7], TK_OR);
  EXPECT_EQ(rpns[8], TK_QUEST);
  EXPECT_EQ(rpns[9], TK_CONCAT);
  EXPECT_EQ(rpns[10], 'e');
  EXPECT_EQ(rpns[11], TK_CONCAT);
  EXPECT_EQ(rpns[12], TK_EOF);
}

TEST(Preprocessing, ErrorSimple) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("(a", raw).Process();

  auto& tokens = raw.Tokens();

  EXPECT_FALSE(raw.Check());

  TokenSequence rpn(TokenSequence::RPN);
  RPNTransformer(raw, rpn).Transform();
  auto rpns = rpn.Tokens();

  EXPECT_EQ(rpns[0], TK_ERROR);
}
