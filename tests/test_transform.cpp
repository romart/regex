
#include <gtest/gtest.h>

#include <regex.hpp>
#include <iostream>


TEST(Transforming, Empty) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("", raw).Process();

  TokenSequence rpn(TokenSequence::RPN);
  RPNTransformer(raw, rpn).Transform();
  auto rpns = rpn.Tokens();

  EXPECT_EQ(rpns.size(), 1);
  EXPECT_EQ(rpns[0], TK_EOF);

  TokenSequence pre(TokenSequence::PRE);
  PrefixTransformer(raw, pre).Transform();
  auto pres = pre.Tokens();

  EXPECT_EQ(pres.size(), 1);
  EXPECT_EQ(pres[0], TK_EOF);
}

TEST(Transforming, Simple) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("a", raw).Process();
  TokenSequence rpn(TokenSequence::RPN);
  RPNTransformer(raw, rpn).Transform();
  auto rpns = rpn.Tokens();

  EXPECT_EQ(rpns.size(), 2);
  EXPECT_EQ(rpns[0], 'a');
  EXPECT_EQ(rpns[1], TK_EOF);

  TokenSequence pre(TokenSequence::PRE);
  PrefixTransformer(raw, pre).Transform();
  auto pres = pre.Tokens();

  EXPECT_EQ(pres.size(), 2);
  EXPECT_EQ(pres[0], 'a');
  EXPECT_EQ(pres[1], TK_EOF);
}

TEST(Transforming, AB) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("ab", raw).Process();
  TokenSequence rpn(TokenSequence::RPN);
  RPNTransformer(raw, rpn).Transform();

  auto rpns = rpn.Tokens();

  EXPECT_EQ(rpns.size(), 4);
  EXPECT_EQ(rpns[0], 'a');
  EXPECT_EQ(rpns[1], 'b');
  EXPECT_EQ(rpns[2], TK_CONCAT);
  EXPECT_EQ(rpns[3], TK_EOF);

  TokenSequence pre(TokenSequence::PRE);
  PrefixTransformer(raw, pre).Transform();
  auto pres = pre.Tokens();

  EXPECT_EQ(pres.size(), 4);
  EXPECT_EQ(pres[0], TK_CONCAT);
  EXPECT_EQ(pres[1], 'a');
  EXPECT_EQ(pres[2], 'b');
  EXPECT_EQ(pres[3], TK_EOF);
}

TEST(Transforming, A_B) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("a|b", raw).Process();
  TokenSequence rpn(TokenSequence::RPN);
  RPNTransformer(raw, rpn).Transform();

  auto rpns = rpn.Tokens();

  EXPECT_EQ(rpns.size(), 4);
  EXPECT_EQ(rpns[0], 'a');
  EXPECT_EQ(rpns[1], 'b');
  EXPECT_EQ(rpns[2], TK_OR);
  EXPECT_EQ(rpns[3], TK_EOF);

  TokenSequence pre(TokenSequence::PRE);
  PrefixTransformer(raw, pre).Transform();
  auto pres = pre.Tokens();

  EXPECT_EQ(pres.size(), 4);
  EXPECT_EQ(pres[0], TK_OR);
  EXPECT_EQ(pres[1], 'a');
  EXPECT_EQ(pres[2], 'b');
  EXPECT_EQ(pres[3], TK_EOF);
}

TEST(Transforming, A_B_C) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("a|b|c", raw).Process();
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

  TokenSequence pre(TokenSequence::PRE);
  PrefixTransformer(raw, pre).Transform();
  auto pres = pre.Tokens();

  EXPECT_EQ(pres.size(), 6);
  EXPECT_EQ(pres[0], TK_OR);
  EXPECT_EQ(pres[1], TK_OR);
  EXPECT_EQ(pres[2], 'a');
  EXPECT_EQ(pres[3], 'b');
  EXPECT_EQ(pres[4], 'c');
  EXPECT_EQ(pres[5], TK_EOF);
}


TEST(Transforming, PARENS_A_B) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("(a|b)", raw).Process();
  TokenSequence rpn(TokenSequence::RPN);
  RPNTransformer(raw, rpn).Transform();

  auto rpns = rpn.Tokens();

  EXPECT_EQ(rpns.size(), 6);
  EXPECT_EQ(rpns[0], TK_LPAREN);
  EXPECT_EQ(rpns[1], 'a');
  EXPECT_EQ(rpns[2], 'b');
  EXPECT_EQ(rpns[3], TK_OR);
  EXPECT_EQ(rpns[4], TK_RPAREN);
  EXPECT_EQ(rpns[5], TK_EOF);

  TokenSequence pre(TokenSequence::PRE);
  PrefixTransformer(raw, pre).Transform();
  auto pres = pre.Tokens();

  EXPECT_EQ(pres.size(), 6);
  EXPECT_EQ(pres[0], TK_LPAREN);
  EXPECT_EQ(pres[1], TK_OR);
  EXPECT_EQ(pres[2], 'a');
  EXPECT_EQ(pres[3], 'b');
  EXPECT_EQ(pres[4], TK_RPAREN);
  EXPECT_EQ(pres[5], TK_EOF);
}

TEST(Transforming, APlusBPlus) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("a+b+", raw).Process();
  TokenSequence rpn(TokenSequence::RPN);
  RPNTransformer(raw, rpn).Transform();

  auto rpns = rpn.Tokens();

  EXPECT_EQ(rpns.size(), 6);
  EXPECT_EQ(rpns[0], 'a');
  EXPECT_EQ(rpns[1], TK_PLUS);
  EXPECT_EQ(rpns[2], 'b');
  EXPECT_EQ(rpns[3], TK_PLUS);
  EXPECT_EQ(rpns[4], TK_CONCAT);
  EXPECT_EQ(rpns[5], TK_EOF);

  TokenSequence pre(TokenSequence::PRE);
  PrefixTransformer(raw, pre).Transform();
  auto pres = pre.Tokens();

  EXPECT_EQ(pres.size(), 6);
  EXPECT_EQ(pres[0], TK_CONCAT);
  EXPECT_EQ(pres[1], TK_PLUS);
  EXPECT_EQ(pres[2], 'a');
  EXPECT_EQ(pres[3], TK_PLUS);
  EXPECT_EQ(pres[4], 'b');
  EXPECT_EQ(pres[5], TK_EOF);
}

TEST(Transforming, APlusBPlusParen) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("(a+)(b+)", raw).Process();
  TokenSequence rpn(TokenSequence::RPN);
  RPNTransformer(raw, rpn).Transform();

  auto rpns = rpn.Tokens();

  EXPECT_EQ(rpns.size(), 10);
  EXPECT_EQ(rpns[0], TK_LPAREN);
  EXPECT_EQ(rpns[1], 'a');
  EXPECT_EQ(rpns[2], TK_PLUS);
  EXPECT_EQ(rpns[3], TK_RPAREN);
  EXPECT_EQ(rpns[4], TK_LPAREN);
  EXPECT_EQ(rpns[5], 'b');
  EXPECT_EQ(rpns[6], TK_PLUS);
  EXPECT_EQ(rpns[7], TK_RPAREN);
  EXPECT_EQ(rpns[8], TK_CONCAT);
  EXPECT_EQ(rpns[9], TK_EOF);

  TokenSequence pre(TokenSequence::PRE);
  PrefixTransformer(raw, pre).Transform();
  auto pres = pre.Tokens();

  EXPECT_EQ(pres.size(), 10);
  EXPECT_EQ(pres[0], TK_CONCAT);
  EXPECT_EQ(pres[1], TK_LPAREN);
  EXPECT_EQ(pres[2], TK_PLUS);
  EXPECT_EQ(pres[3], 'a');
  EXPECT_EQ(pres[4], TK_RPAREN);
  EXPECT_EQ(pres[5], TK_LPAREN);
  EXPECT_EQ(pres[6], TK_PLUS);
  EXPECT_EQ(pres[7], 'b');
  EXPECT_EQ(pres[8], TK_RPAREN);
  EXPECT_EQ(pres[9], TK_EOF);
}

TEST(Transforming, PARENS_A_B_Closure) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("(a|b)*", raw).Process();
  TokenSequence rpn(TokenSequence::RPN);
  RPNTransformer(raw, rpn).Transform();

  auto rpns = rpn.Tokens();

  EXPECT_EQ(rpns.size(), 7);
  EXPECT_EQ(rpns[0], TK_LPAREN);
  EXPECT_EQ(rpns[1], 'a');
  EXPECT_EQ(rpns[2], 'b');
  EXPECT_EQ(rpns[3], TK_OR);
  EXPECT_EQ(rpns[4], TK_RPAREN);
  EXPECT_EQ(rpns[5], TK_STAR);
  EXPECT_EQ(rpns[6], TK_EOF);

  TokenSequence pre(TokenSequence::PRE);
  PrefixTransformer(raw, pre).Transform();
  auto pres = pre.Tokens();

  EXPECT_EQ(pres.size(), 7);
  EXPECT_EQ(pres[0], TK_STAR);
  EXPECT_EQ(pres[1], TK_LPAREN);
  EXPECT_EQ(pres[2], TK_OR);
  EXPECT_EQ(pres[3], 'a');
  EXPECT_EQ(pres[4], 'b');
  EXPECT_EQ(pres[5], TK_RPAREN);
  EXPECT_EQ(pres[6], TK_EOF);
}

TEST(Transforming, PARENS_A_Escaped_Closure) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("(a|\\*)*", raw).Process();
  TokenSequence rpn(TokenSequence::RPN);
  RPNTransformer(raw, rpn).Transform();

  auto rpns = rpn.Tokens();

  EXPECT_EQ(rpns.size(), 7);
  EXPECT_EQ(rpns[0], TK_LPAREN);
  EXPECT_EQ(rpns[1], 'a');
  EXPECT_EQ(rpns[2], '*');
  EXPECT_EQ(rpns[3], TK_OR);
  EXPECT_EQ(rpns[4], TK_RPAREN);
  EXPECT_EQ(rpns[5], TK_STAR);
  EXPECT_EQ(rpns[6], TK_EOF);

  TokenSequence pre(TokenSequence::PRE);
  PrefixTransformer(raw, pre).Transform();
  auto pres = pre.Tokens();

  EXPECT_EQ(pres.size(), 7);
  EXPECT_EQ(pres[0], TK_STAR);
  EXPECT_EQ(pres[1], TK_LPAREN);
  EXPECT_EQ(pres[2], TK_OR);
  EXPECT_EQ(pres[3], 'a');
  EXPECT_EQ(pres[4], '*');
  EXPECT_EQ(pres[5], TK_RPAREN);
  EXPECT_EQ(pres[6], TK_EOF);
}

TEST(Transforming, KTPaperExample) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("a(b|c)*d", raw).Process();
  TokenSequence rpn(TokenSequence::RPN);
  RPNTransformer(raw, rpn).Transform();

  auto rpns = rpn.Tokens();

  EXPECT_EQ(rpns.size(), 11);
  EXPECT_EQ(rpns[0], 'a');
  EXPECT_EQ(rpns[1], TK_LPAREN);
  EXPECT_EQ(rpns[2], 'b');
  EXPECT_EQ(rpns[3], 'c');
  EXPECT_EQ(rpns[4], TK_OR);
  EXPECT_EQ(rpns[5], TK_RPAREN);
  EXPECT_EQ(rpns[6], TK_STAR);
  EXPECT_EQ(rpns[7], TK_CONCAT);
  EXPECT_EQ(rpns[8], 'd');
  EXPECT_EQ(rpns[9], TK_CONCAT);
  EXPECT_EQ(rpns[10], TK_EOF);

  TokenSequence pre(TokenSequence::PRE);
  PrefixTransformer(raw, pre).Transform();
  auto pres = pre.Tokens();

  EXPECT_EQ(pres.size(), 11);
  EXPECT_EQ(pres[0], TK_CONCAT);
  EXPECT_EQ(pres[1], TK_CONCAT);
  EXPECT_EQ(pres[2], 'a');
  EXPECT_EQ(pres[3], TK_STAR);
  EXPECT_EQ(pres[4], TK_LPAREN);
  EXPECT_EQ(pres[5], TK_OR);
  EXPECT_EQ(pres[6], 'b');
  EXPECT_EQ(pres[7], 'c');
  EXPECT_EQ(pres[8], TK_RPAREN);
  EXPECT_EQ(pres[9], 'd');
  EXPECT_EQ(pres[10], TK_EOF);
}

TEST(Transforming, KTCoxExample) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("a(bb)+a", raw).Process();
  TokenSequence rpn(TokenSequence::RPN);
  RPNTransformer(raw, rpn).Transform();

  auto rpns = rpn.Tokens();

  EXPECT_EQ(rpns.size(), 11);
  EXPECT_EQ(rpns[0], 'a');
  EXPECT_EQ(rpns[1], TK_LPAREN);
  EXPECT_EQ(rpns[2], 'b');
  EXPECT_EQ(rpns[3], 'b');
  EXPECT_EQ(rpns[4], TK_CONCAT);
  EXPECT_EQ(rpns[5], TK_RPAREN);
  EXPECT_EQ(rpns[6], TK_PLUS);
  EXPECT_EQ(rpns[7], TK_CONCAT);
  EXPECT_EQ(rpns[8], 'a');
  EXPECT_EQ(rpns[9], TK_CONCAT);
  EXPECT_EQ(rpns[10], TK_EOF);

  TokenSequence pre(TokenSequence::PRE);
  PrefixTransformer(raw, pre).Transform();
  auto pres = pre.Tokens();


  EXPECT_EQ(pres.size(), 11);
  EXPECT_EQ(pres[0], TK_CONCAT);
  EXPECT_EQ(pres[1], TK_CONCAT);
  EXPECT_EQ(pres[2], 'a');
  EXPECT_EQ(pres[3], TK_PLUS);
  EXPECT_EQ(pres[4], TK_LPAREN);
  EXPECT_EQ(pres[5], TK_CONCAT);
  EXPECT_EQ(pres[6], 'b');
  EXPECT_EQ(pres[7], 'b');
  EXPECT_EQ(pres[8], TK_RPAREN);
  EXPECT_EQ(pres[9], 'a');
  EXPECT_EQ(pres[10], TK_EOF);
}

TEST(Transforming, KTCox2Example) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("a(bb)+.*a", raw).Process();
  TokenSequence rpn(TokenSequence::RPN);
  RPNTransformer(raw, rpn).Transform();

  auto& rpns = rpn.Tokens();

  EXPECT_EQ(rpns.size(), 14);
  EXPECT_EQ(rpns[0], 'a');
  EXPECT_EQ(rpns[1], TK_LPAREN);
  EXPECT_EQ(rpns[2], 'b');
  EXPECT_EQ(rpns[3], 'b');
  EXPECT_EQ(rpns[4], TK_CONCAT);
  EXPECT_EQ(rpns[5], TK_RPAREN);
  EXPECT_EQ(rpns[6], TK_PLUS);
  EXPECT_EQ(rpns[7], TK_CONCAT);
  EXPECT_EQ(rpns[8], TK_DOT);
  EXPECT_EQ(rpns[9], TK_STAR);
  EXPECT_EQ(rpns[10], TK_CONCAT);
  EXPECT_EQ(rpns[11], 'a');
  EXPECT_EQ(rpns[12], TK_CONCAT);
  EXPECT_EQ(rpns[13], TK_EOF);

  TokenSequence pre(TokenSequence::PRE);
  PrefixTransformer(raw, pre).Transform();
  auto pres = pre.Tokens();

  EXPECT_EQ(pres.size(), 14);
  EXPECT_EQ(pres[0], TK_CONCAT);
  EXPECT_EQ(pres[1], TK_CONCAT);
  EXPECT_EQ(pres[2], TK_CONCAT);
  EXPECT_EQ(pres[3], 'a');
  EXPECT_EQ(pres[4], TK_PLUS);
  EXPECT_EQ(pres[5], TK_LPAREN);
  EXPECT_EQ(pres[6], TK_CONCAT);
  EXPECT_EQ(pres[7], 'b');
  EXPECT_EQ(pres[8], 'b');
  EXPECT_EQ(pres[9], TK_RPAREN);
  EXPECT_EQ(pres[10], TK_STAR);
  EXPECT_EQ(pres[11], TK_DOT);
  EXPECT_EQ(pres[12], 'a');
  EXPECT_EQ(pres[13], TK_EOF);
}

TEST(Transforming, Complex1) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("a((b|c*)+|d)?e", raw).Process();
  TokenSequence rpn(TokenSequence::RPN);
  RPNTransformer(raw, rpn).Transform();

  auto rpns = rpn.Tokens();

  EXPECT_EQ(rpns.size(), 17);
  EXPECT_EQ(rpns[0], 'a');
  EXPECT_EQ(rpns[1], TK_LPAREN);
  EXPECT_EQ(rpns[2], TK_LPAREN);
  EXPECT_EQ(rpns[3], 'b');
  EXPECT_EQ(rpns[4], 'c');
  EXPECT_EQ(rpns[5], TK_STAR);
  EXPECT_EQ(rpns[6], TK_OR);
  EXPECT_EQ(rpns[7], TK_RPAREN);
  EXPECT_EQ(rpns[8], TK_PLUS);
  EXPECT_EQ(rpns[9], 'd');
  EXPECT_EQ(rpns[10], TK_OR);
  EXPECT_EQ(rpns[11], TK_RPAREN);
  EXPECT_EQ(rpns[12], TK_QUEST);
  EXPECT_EQ(rpns[13], TK_CONCAT);
  EXPECT_EQ(rpns[14], 'e');
  EXPECT_EQ(rpns[15], TK_CONCAT);
  EXPECT_EQ(rpns[16], TK_EOF);

  TokenSequence pre(TokenSequence::PRE);
  PrefixTransformer(raw, pre).Transform();
  auto pres = pre.Tokens();

  EXPECT_EQ(pres.size(), 17);
  EXPECT_EQ(pres[0], TK_CONCAT);
  EXPECT_EQ(pres[1], TK_CONCAT);
  EXPECT_EQ(pres[2], 'a');
  EXPECT_EQ(pres[3], TK_QUEST);
  EXPECT_EQ(pres[4], TK_LPAREN);
  EXPECT_EQ(pres[5], TK_OR);
  EXPECT_EQ(pres[6], TK_PLUS);
  EXPECT_EQ(pres[7], TK_LPAREN);
  EXPECT_EQ(pres[8], TK_OR);
  EXPECT_EQ(pres[9], 'b');
  EXPECT_EQ(pres[10], TK_STAR);
  EXPECT_EQ(pres[11], 'c');
  EXPECT_EQ(pres[12], TK_RPAREN);
  EXPECT_EQ(pres[13], 'd');
  EXPECT_EQ(pres[14], TK_RPAREN);
  EXPECT_EQ(pres[15], 'e');
  EXPECT_EQ(pres[16], TK_EOF);
}

TEST(Transforming, Complex2) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("a(b.b.b)+.*(c|d|e)+a", raw).Process();
  TokenSequence rpn(TokenSequence::RPN);
  RPNTransformer(raw, rpn).Transform();

  auto rpns = rpn.Tokens();

  EXPECT_EQ(rpns.size(), 29);
  EXPECT_EQ(rpns[0], 'a');
  EXPECT_EQ(rpns[1], TK_LPAREN);
  EXPECT_EQ(rpns[2], 'b');
  EXPECT_EQ(rpns[3], TK_DOT);
  EXPECT_EQ(rpns[4], TK_CONCAT);
  EXPECT_EQ(rpns[5], 'b');
  EXPECT_EQ(rpns[6], TK_CONCAT);
  EXPECT_EQ(rpns[7], TK_DOT);
  EXPECT_EQ(rpns[8], TK_CONCAT);
  EXPECT_EQ(rpns[9], 'b');
  EXPECT_EQ(rpns[10], TK_CONCAT);
  EXPECT_EQ(rpns[11], TK_RPAREN);
  EXPECT_EQ(rpns[12], TK_PLUS);
  EXPECT_EQ(rpns[13], TK_CONCAT);
  EXPECT_EQ(rpns[14], TK_DOT);
  EXPECT_EQ(rpns[15], TK_STAR);
  EXPECT_EQ(rpns[16], TK_CONCAT);
  EXPECT_EQ(rpns[17], TK_LPAREN);
  EXPECT_EQ(rpns[18], 'c');
  EXPECT_EQ(rpns[19], 'd');
  EXPECT_EQ(rpns[20], TK_OR);
  EXPECT_EQ(rpns[21], 'e');
  EXPECT_EQ(rpns[22], TK_OR);
  EXPECT_EQ(rpns[23], TK_RPAREN);
  EXPECT_EQ(rpns[24], TK_PLUS);
  EXPECT_EQ(rpns[25], TK_CONCAT);
  EXPECT_EQ(rpns[26], 'a');
  EXPECT_EQ(rpns[27], TK_CONCAT);
  EXPECT_EQ(rpns[28], TK_EOF);


  TokenSequence pre(TokenSequence::PRE);
  PrefixTransformer(raw, pre).Transform();
  auto pres = pre.Tokens();

  EXPECT_EQ(pres.size(), 29);
  EXPECT_EQ(pres[0], TK_CONCAT);
  EXPECT_EQ(pres[1], TK_CONCAT);
  EXPECT_EQ(pres[2], TK_CONCAT);
  EXPECT_EQ(pres[3], TK_CONCAT);
  EXPECT_EQ(pres[4], 'a');
  EXPECT_EQ(pres[5], TK_PLUS);
  EXPECT_EQ(pres[6], TK_LPAREN);
  EXPECT_EQ(pres[7], TK_CONCAT);
  EXPECT_EQ(pres[8], TK_CONCAT);
  EXPECT_EQ(pres[9], TK_CONCAT);
  EXPECT_EQ(pres[10], TK_CONCAT);
  EXPECT_EQ(pres[11], 'b');
  EXPECT_EQ(pres[12], TK_DOT);
  EXPECT_EQ(pres[13], 'b');
  EXPECT_EQ(pres[14], TK_DOT);
  EXPECT_EQ(pres[15], 'b');
  EXPECT_EQ(pres[16], TK_RPAREN);
  EXPECT_EQ(pres[17], TK_STAR);
  EXPECT_EQ(pres[18], TK_DOT);
  EXPECT_EQ(pres[19], TK_PLUS);
  EXPECT_EQ(pres[20], TK_LPAREN);
  EXPECT_EQ(pres[21], TK_OR);
  EXPECT_EQ(pres[22], TK_OR);
  EXPECT_EQ(pres[23], 'c');
  EXPECT_EQ(pres[24], 'd');
  EXPECT_EQ(pres[25], 'e');
  EXPECT_EQ(pres[26], TK_RPAREN);
  EXPECT_EQ(pres[27], 'a');
  EXPECT_EQ(pres[28], TK_EOF);
}

TEST(Transforming, RepeatExprLimited) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("(a|b){1,2}", raw).Process();

  TokenSequence pre(TokenSequence::PRE);
  PrefixTransformer(raw, pre).Transform();
  auto pres = pre.Tokens();

  pre.Dump(std::cout);
  std::cout << std::endl;

  EXPECT_EQ(pres.size(), 15);
  EXPECT_EQ(pres[0], TK_CONCAT);
  EXPECT_EQ(pres[1], TK_LPAREN);
  EXPECT_EQ(pres[2], TK_GLUED_GROUP + 0);
  EXPECT_EQ(pres[3], TK_OR);
  EXPECT_EQ(pres[4], 'a');
  EXPECT_EQ(pres[5], 'b');
  EXPECT_EQ(pres[6], TK_RPAREN);
  EXPECT_EQ(pres[7], TK_QUEST);
  EXPECT_EQ(pres[8], TK_LPAREN);
  EXPECT_EQ(pres[9], TK_GLUED_GROUP + 0);
  EXPECT_EQ(pres[10], TK_OR);
  EXPECT_EQ(pres[11], 'a');
  EXPECT_EQ(pres[12], 'b');
  EXPECT_EQ(pres[13], TK_RPAREN);
  EXPECT_EQ(pres[14], TK_EOF);
}

TEST(Transforming, ErrorSimple) {
  TokenSequence raw(TokenSequence::RAW);
  PatternPreprocessor("(a", raw).Process();
  TokenSequence rpn(TokenSequence::RPN);
  RPNTransformer(raw, rpn).Transform();
  auto rpns = rpn.Tokens();

  EXPECT_EQ(rpns[0], TK_ERROR);

  TokenSequence pre(TokenSequence::PRE);
  PrefixTransformer(raw, pre).Transform();
  auto pres = pre.Tokens();

  EXPECT_EQ(pres[0], TK_ERROR);
}
