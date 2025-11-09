
#include <gtest/gtest.h>

#include <regex.hpp>
#include <iostream>

TEST(BytecodeCompiler, Empty) {
  VmRegex regex = compileVmPre("");

  EXPECT_EQ(regex.Size(), 3);
  EXPECT_EQ(regex[0], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 0 }));
  EXPECT_EQ(regex[1], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 0 }));
  EXPECT_EQ(regex[2], Insn { .opcode = VmOpcode::BC_MATCH });
}

TEST(BytecodeCompiler, Simple) {
  VmRegex regex = compileVmPre("a");

  EXPECT_EQ(regex.Size(), 4);
  EXPECT_EQ(regex[0], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 0 }));
  EXPECT_EQ(regex[1], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'a' }));
  EXPECT_EQ(regex[2], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 0 }));
  EXPECT_EQ(regex[3], Insn { .opcode = VmOpcode::BC_MATCH });
}

TEST(BytecodeCompiler, AB) {
  VmRegex regex = compileVmPre("ab");

  EXPECT_EQ(regex.Size(), 5);
  EXPECT_EQ(regex[0], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 0 }));
  EXPECT_EQ(regex[1], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'a' }));
  EXPECT_EQ(regex[2], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'b' }));
  EXPECT_EQ(regex[3], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 0 }));
  EXPECT_EQ(regex[4], Insn { .opcode = VmOpcode::BC_MATCH });
}

TEST(BytecodeCompiler, A_B) {
  VmRegex regex = compileVmPre("a|b");

  EXPECT_EQ(regex.Size(), 7);
  EXPECT_EQ(regex[0], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 0 }));
  EXPECT_EQ(regex[1], (Insn { .opcode = VmOpcode::BC_SPLIT, .next = {2, 4}}));
  EXPECT_EQ(regex[2], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'a' }));
  EXPECT_EQ(regex[3], (Insn { .opcode = VmOpcode::BC_JMP, .next = {5, 0}}));
  EXPECT_EQ(regex[4], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'b' }));
  EXPECT_EQ(regex[5], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 0 }));
  EXPECT_EQ(regex[6], Insn { .opcode = VmOpcode::BC_MATCH });
}

TEST(BytecodeCompiler, APlus) {
  VmRegex regex = compileVmPre("a+");

  EXPECT_EQ(regex.Size(), 5);
  EXPECT_EQ(regex[0], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 0 }));
  EXPECT_EQ(regex[1], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'a' }));
  EXPECT_EQ(regex[2], (Insn { .opcode = VmOpcode::BC_SPLIT, .next = {1, 3}}));
  EXPECT_EQ(regex[3], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 0 }));
  EXPECT_EQ(regex[4], Insn { .opcode = VmOpcode::BC_MATCH });
}

TEST(BytecodeCompiler, AStar) {
  VmRegex regex = compileVmPre("a*");

  EXPECT_EQ(regex.Size(), 6);
  EXPECT_EQ(regex[0], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 0 }));
  EXPECT_EQ(regex[1], (Insn { .opcode = VmOpcode::BC_SPLIT, .next = {2, 4}}));
  EXPECT_EQ(regex[2], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'a' }));
  EXPECT_EQ(regex[3], (Insn { .opcode = VmOpcode::BC_JMP, .next = {1, 0}}));
  EXPECT_EQ(regex[4], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 0 }));
  EXPECT_EQ(regex[5], Insn { .opcode = VmOpcode::BC_MATCH });
}

TEST(BytecodeCompiler, AQuest) {
  VmRegex regex = compileVmPre("a?");

  EXPECT_EQ(regex.Size(), 5);
  EXPECT_EQ(regex[0], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 0 }));
  EXPECT_EQ(regex[1], (Insn { .opcode = VmOpcode::BC_SPLIT, .next = {2, 3}}));
  EXPECT_EQ(regex[2], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'a' }));
  EXPECT_EQ(regex[3], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 0 }));
  EXPECT_EQ(regex[4], Insn { .opcode = VmOpcode::BC_MATCH });
}

TEST(BytecodeCompiler, Dot) {
  VmRegex regex = compileVmPre(".");

  EXPECT_EQ(regex.Size(), 4);
  EXPECT_EQ(regex[0], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 0 }));
  EXPECT_EQ(regex[1], (Insn { .opcode = VmOpcode::BC_DOT}));
  EXPECT_EQ(regex[2], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 0 }));
  EXPECT_EQ(regex[3], Insn { .opcode = VmOpcode::BC_MATCH });
}

TEST(BytecodeCompiler, A_B_C) {
  VmRegex regex = compileVmPre("a|b|c");

  EXPECT_EQ(regex.Size(), 10);
  EXPECT_EQ(regex[0], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 0 }));
  EXPECT_EQ(regex[1], (Insn { .opcode = VmOpcode::BC_SPLIT, .next = {2, 7}}));
  EXPECT_EQ(regex[2], (Insn { .opcode = VmOpcode::BC_SPLIT, .next = {3, 5}}));
  EXPECT_EQ(regex[3], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'a' }));
  EXPECT_EQ(regex[4], (Insn { .opcode = VmOpcode::BC_JMP, .next = {6, 0}}));
  EXPECT_EQ(regex[5], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'b' }));
  EXPECT_EQ(regex[6], (Insn { .opcode = VmOpcode::BC_JMP, .next = {8, 0}}));
  EXPECT_EQ(regex[7], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'c' }));
  EXPECT_EQ(regex[8], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 0 }));
  EXPECT_EQ(regex[9], Insn { .opcode = VmOpcode::BC_MATCH });
}


TEST(BytecodeCompiler, PARENS_A_B) {
  VmRegex regex = compileVmPre("(a|b)");

  EXPECT_EQ(regex.Size(), 9);
  EXPECT_EQ(regex[0], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 0 }));
  EXPECT_EQ(regex[1], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 1 }));
  EXPECT_EQ(regex[2], (Insn { .opcode = VmOpcode::BC_SPLIT, .next = {3, 5}}));
  EXPECT_EQ(regex[3], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'a' }));
  EXPECT_EQ(regex[4], (Insn { .opcode = VmOpcode::BC_JMP, .next = {6, 0}}));
  EXPECT_EQ(regex[5], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'b' }));
  EXPECT_EQ(regex[6], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 1 }));
  EXPECT_EQ(regex[7], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 0 }));
  EXPECT_EQ(regex[8], Insn { .opcode = VmOpcode::BC_MATCH });
}

TEST(BytecodeCompiler, APlusBPlus) {
  VmRegex regex = compileVmPre("a+b+");

  EXPECT_EQ(regex.Size(), 7);
  EXPECT_EQ(regex[0], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 0 }));
  EXPECT_EQ(regex[1], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'a' }));
  EXPECT_EQ(regex[2], (Insn { .opcode = VmOpcode::BC_SPLIT, .next = {1, 3}}));
  EXPECT_EQ(regex[3], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'b' }));
  EXPECT_EQ(regex[4], (Insn { .opcode = VmOpcode::BC_SPLIT, .next = {3, 5}}));
  EXPECT_EQ(regex[5], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 0 }));
  EXPECT_EQ(regex[6], Insn { .opcode = VmOpcode::BC_MATCH });
}

TEST(BytecodeCompiler, APlusBPlusParen) {
  VmRegex regex = compileVmPre("(a+)(b+)");

  EXPECT_EQ(regex.Size(), 11);
  EXPECT_EQ(regex[0], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 0 }));
  EXPECT_EQ(regex[1], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 1 }));
  EXPECT_EQ(regex[2], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'a' }));
  EXPECT_EQ(regex[3], (Insn { .opcode = VmOpcode::BC_SPLIT, .next = {2, 4}}));
  EXPECT_EQ(regex[4], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 1 }));
  EXPECT_EQ(regex[5], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 2 }));
  EXPECT_EQ(regex[6], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'b' }));
  EXPECT_EQ(regex[7], (Insn { .opcode = VmOpcode::BC_SPLIT, .next = {6, 8}}));
  EXPECT_EQ(regex[8], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 2 }));
  EXPECT_EQ(regex[9], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 0 }));
  EXPECT_EQ(regex[10], Insn { .opcode = VmOpcode::BC_MATCH });
}

TEST(BytecodeCompiler, PARENS_A_B_Closure) {
  VmRegex regex = compileVmPre("(a|b)*");

  EXPECT_EQ(regex.Size(), 11);
  EXPECT_EQ(regex[0], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 0 }));
  EXPECT_EQ(regex[1], (Insn { .opcode = VmOpcode::BC_SPLIT, .next = {2, 9}}));
  EXPECT_EQ(regex[2], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 1 }));
  EXPECT_EQ(regex[3], (Insn { .opcode = VmOpcode::BC_SPLIT, .next = {4, 6}}));
  EXPECT_EQ(regex[4], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'a' }));
  EXPECT_EQ(regex[5], (Insn { .opcode = VmOpcode::BC_JMP, .next = {7, 0}}));
  EXPECT_EQ(regex[6], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'b' }));
  EXPECT_EQ(regex[7], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 1 }));
  EXPECT_EQ(regex[8], (Insn { .opcode = VmOpcode::BC_JMP, .next = {1, 0}}));
  EXPECT_EQ(regex[9], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 0 }));
  EXPECT_EQ(regex[10], Insn { .opcode = VmOpcode::BC_MATCH });
}

TEST(BytecodeCompiler, PARENS_A_Escaped_Closure) {
  VmRegex regex = compileVmPre("(a|\\*)*");

  EXPECT_EQ(regex.Size(), 11);
  EXPECT_EQ(regex[0], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 0 }));
  EXPECT_EQ(regex[1], (Insn { .opcode = VmOpcode::BC_SPLIT, .next = {2, 9}}));
  EXPECT_EQ(regex[2], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 1 }));
  EXPECT_EQ(regex[3], (Insn { .opcode = VmOpcode::BC_SPLIT, .next = {4, 6}}));
  EXPECT_EQ(regex[4], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'a' }));
  EXPECT_EQ(regex[5], (Insn { .opcode = VmOpcode::BC_JMP, .next = {7, 0}}));
  EXPECT_EQ(regex[6], (Insn { .opcode = VmOpcode::BC_CHAR, .c = '*' }));
  EXPECT_EQ(regex[7], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 1 }));
  EXPECT_EQ(regex[8], (Insn { .opcode = VmOpcode::BC_JMP, .next = {1, 0}}));
  EXPECT_EQ(regex[9], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 0 }));
  EXPECT_EQ(regex[10], Insn { .opcode = VmOpcode::BC_MATCH });
}

TEST(BytecodeCompiler, KTPaperExample) {
  VmRegex regex = compileVmPre("a(b|c)*d");

  EXPECT_EQ(regex.Size(), 13);
  EXPECT_EQ(regex[0], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 0 }));
  EXPECT_EQ(regex[1], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'a' }));
  EXPECT_EQ(regex[2], (Insn { .opcode = VmOpcode::BC_SPLIT, .next = {3, 10}}));
  EXPECT_EQ(regex[3], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 1 }));
  EXPECT_EQ(regex[4], (Insn { .opcode = VmOpcode::BC_SPLIT, .next = {5, 7}}));
  EXPECT_EQ(regex[5], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'b' }));
  EXPECT_EQ(regex[6], (Insn { .opcode = VmOpcode::BC_JMP, .next = {8, 0}}));
  EXPECT_EQ(regex[7], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'c' }));
  EXPECT_EQ(regex[8], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 1 }));
  EXPECT_EQ(regex[9], (Insn { .opcode = VmOpcode::BC_JMP, .next = {2, 0}}));
  EXPECT_EQ(regex[10], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'd' }));
  EXPECT_EQ(regex[11], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 0 }));
  EXPECT_EQ(regex[12], Insn { .opcode = VmOpcode::BC_MATCH });
}

TEST(BytecodeCompiler, KTCoxExample) {
  VmRegex regex = compileVmPre("a(bb)+a");

  EXPECT_EQ(regex.Size(), 10);
  EXPECT_EQ(regex[0], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 0 }));
  EXPECT_EQ(regex[1], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'a' }));
  EXPECT_EQ(regex[2], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 1 }));
  EXPECT_EQ(regex[3], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'b' }));
  EXPECT_EQ(regex[4], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'b' }));
  EXPECT_EQ(regex[5], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 1 }));
  EXPECT_EQ(regex[6], (Insn { .opcode = VmOpcode::BC_SPLIT, .next = {2, 7}}));
  EXPECT_EQ(regex[7], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'a' }));
  EXPECT_EQ(regex[8], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 0 }));
  EXPECT_EQ(regex[9], Insn { .opcode = VmOpcode::BC_MATCH });
}

TEST(BytecodeCompiler, KTCox2Example) {
  VmRegex regex = compileVmPre("a(bb)+.*a");

  EXPECT_EQ(regex.Size(), 13);
  EXPECT_EQ(regex[0], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 0 }));
  EXPECT_EQ(regex[1], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'a' }));
  EXPECT_EQ(regex[2], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 1 }));
  EXPECT_EQ(regex[3], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'b' }));
  EXPECT_EQ(regex[4], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'b' }));
  EXPECT_EQ(regex[5], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 1 }));
  EXPECT_EQ(regex[6], (Insn { .opcode = VmOpcode::BC_SPLIT, .next = {2, 7}}));
  EXPECT_EQ(regex[7], (Insn { .opcode = VmOpcode::BC_SPLIT, .next = {8, 10}}));
  EXPECT_EQ(regex[8], (Insn { .opcode = VmOpcode::BC_DOT}));
  EXPECT_EQ(regex[9], (Insn { .opcode = VmOpcode::BC_JMP, .next = {7, 0}}));
  EXPECT_EQ(regex[10], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'a' }));
  EXPECT_EQ(regex[11], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 0 }));
  EXPECT_EQ(regex[12], Insn { .opcode = VmOpcode::BC_MATCH });
}

TEST(BytecodeCompiler, Complex1) {
  VmRegex regex = compileVmPre("a((b|c*)+|d)?e");

  EXPECT_EQ(regex.Size(), 20);
  EXPECT_EQ(regex[0], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 0 }));
  EXPECT_EQ(regex[1], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'a' }));
  EXPECT_EQ(regex[2], (Insn { .opcode = VmOpcode::BC_SPLIT, .next = {3, 17}}));
  EXPECT_EQ(regex[3], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 1 }));
  EXPECT_EQ(regex[4], (Insn { .opcode = VmOpcode::BC_SPLIT, .next = {5, 15}}));
  EXPECT_EQ(regex[5], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 2 }));
  EXPECT_EQ(regex[6], (Insn { .opcode = VmOpcode::BC_SPLIT, .next = {7, 9}}));
  EXPECT_EQ(regex[7], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'b' }));
  EXPECT_EQ(regex[8], (Insn { .opcode = VmOpcode::BC_JMP, .next = {12, 0}}));
  EXPECT_EQ(regex[9], (Insn { .opcode = VmOpcode::BC_SPLIT, .next = {10, 12}}));
  EXPECT_EQ(regex[10], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'c' }));
  EXPECT_EQ(regex[11], (Insn { .opcode = VmOpcode::BC_JMP, .next = {9, 0}}));
  EXPECT_EQ(regex[12], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 2 }));
  EXPECT_EQ(regex[13], (Insn { .opcode = VmOpcode::BC_SPLIT, .next = {5, 14}}));
  EXPECT_EQ(regex[14], (Insn { .opcode = VmOpcode::BC_JMP, .next = {16, 0}}));
  EXPECT_EQ(regex[15], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'd' }));
  EXPECT_EQ(regex[16], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 1 }));
  EXPECT_EQ(regex[17], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'e' }));
  EXPECT_EQ(regex[18], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 0 }));
  EXPECT_EQ(regex[19], Insn { .opcode = VmOpcode::BC_MATCH });
}

TEST(BytecodeCompiler, Complex2) {
  VmRegex regex = compileVmPre("a(b.b.b)+.*(c|d|e)+a");

  EXPECT_EQ(regex.Size(), 26);
  EXPECT_EQ(regex[0], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 0 }));
  EXPECT_EQ(regex[1], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'a' }));
  EXPECT_EQ(regex[2], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 1 }));
  EXPECT_EQ(regex[3], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'b' }));
  EXPECT_EQ(regex[4], (Insn { .opcode = VmOpcode::BC_DOT}));
  EXPECT_EQ(regex[5], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'b' }));
  EXPECT_EQ(regex[6], (Insn { .opcode = VmOpcode::BC_DOT}));
  EXPECT_EQ(regex[7], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'b' }));
  EXPECT_EQ(regex[8], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 1 }));
  EXPECT_EQ(regex[9], (Insn { .opcode = VmOpcode::BC_SPLIT, .next = {2, 10}}));
  EXPECT_EQ(regex[10], (Insn { .opcode = VmOpcode::BC_SPLIT, .next = {11, 13}}));
  EXPECT_EQ(regex[11], (Insn { .opcode = VmOpcode::BC_DOT}));
  EXPECT_EQ(regex[12], (Insn { .opcode = VmOpcode::BC_JMP, .next = {10, 0}}));
  EXPECT_EQ(regex[13], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 2 }));
  EXPECT_EQ(regex[14], (Insn { .opcode = VmOpcode::BC_SPLIT, .next = {15, 20}}));
  EXPECT_EQ(regex[15], (Insn { .opcode = VmOpcode::BC_SPLIT, .next = {16, 18}}));
  EXPECT_EQ(regex[16], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'c' }));
  EXPECT_EQ(regex[17], (Insn { .opcode = VmOpcode::BC_JMP, .next = {19, 0}}));
  EXPECT_EQ(regex[18], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'd' }));
  EXPECT_EQ(regex[19], (Insn { .opcode = VmOpcode::BC_JMP, .next = {21, 0}}));
  EXPECT_EQ(regex[20], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'e' }));
  EXPECT_EQ(regex[21], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 2 }));
  EXPECT_EQ(regex[22], (Insn { .opcode = VmOpcode::BC_SPLIT, .next = {13, 23}}));
  EXPECT_EQ(regex[23], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'a' }));
  EXPECT_EQ(regex[24], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 0 }));
  EXPECT_EQ(regex[25], Insn { .opcode = VmOpcode::BC_MATCH });
}

TEST(BytecodeCompiler, RepeatSimpleGroup) {
  VmRegex regex = compileVmPre("(a|b){1,2}");

  // regex.Dump(std::cout); std::cout << std::endl;

  EXPECT_EQ(regex.Size(), 16);
  EXPECT_EQ(regex[0], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 0 }));
  EXPECT_EQ(regex[1], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 1 }));
  EXPECT_EQ(regex[2], (Insn { .opcode = VmOpcode::BC_SPLIT, .next = {3, 5}}));
  EXPECT_EQ(regex[3], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'a' }));
  EXPECT_EQ(regex[4], (Insn { .opcode = VmOpcode::BC_JMP, .next = {6, 0}}));
  EXPECT_EQ(regex[5], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'b' }));
  EXPECT_EQ(regex[6], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 1 }));
  EXPECT_EQ(regex[7], (Insn { .opcode = VmOpcode::BC_SPLIT, .next = {8, 14}}));
  EXPECT_EQ(regex[8], (Insn { .opcode = VmOpcode::BC_SAVE, .id = 1 }));
  EXPECT_EQ(regex[9], (Insn { .opcode = VmOpcode::BC_SPLIT, .next = {10, 12}}));
  EXPECT_EQ(regex[10], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'a' }));
  EXPECT_EQ(regex[11], (Insn { .opcode = VmOpcode::BC_JMP, .next = {13, 0}}));
  EXPECT_EQ(regex[12], (Insn { .opcode = VmOpcode::BC_CHAR, .c = 'b' }));
  EXPECT_EQ(regex[13], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 1 }));
  EXPECT_EQ(regex[14], (Insn { .opcode = VmOpcode::BC_CAPTURE, .id = 0 }));
  EXPECT_EQ(regex[15], Insn { .opcode = VmOpcode::BC_MATCH });
}

TEST(BytecodeCompiler, ErrorSimple) {
  VmRegex regex = compileVmPre("(a");

  EXPECT_EQ(regex.Size(), 0);
}
