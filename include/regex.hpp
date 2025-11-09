#pragma once

#include <algorithm>
#include <assert.h>
#include <ostream>
#include <stack>
#include <stdint.h>
#include <vector>

enum Token : int32_t {

  ASCI_CHARACTERS = 0xff,

  TK_DOT,

  TK_CLOSURES_B,

  TK_STAR = TK_CLOSURES_B,
  TK_PLUS,
  TK_QUEST,

  TK_LAZY_STAR,
  TK_LAZY_PLUS,
  TK_LAZY_QUEST,

  TK_CLOSURES_E = TK_LAZY_QUEST,

  TK_RPAREN,
  TK_LPAREN,

  TK_REPETABLES = TK_RPAREN,

  TK_CONCAT = TK_LPAREN + 1,
  TK_OR,

  TK_EOF,

  TK_ERROR,

  TK_REAL_TOKENS,

  TK_GLUED_GROUP,

};

class TokenSequence {

public:
  using TokenValue = int32_t;
  using Storage = std::vector<TokenValue>;
  using iterator = Storage::iterator;
  using const_iterator = Storage::const_iterator;
  using const_reverse_iterator = Storage::const_reverse_iterator;

  enum SeqKind {
    RAW,
    RPN,
    PRE,
  };

  TokenSequence(SeqKind k) : kind(k) {}

  void PushToken(TokenValue t) { tokens.push_back(t); }

  bool Check() const {
    return std::find(tokens.cbegin(), tokens.cend(), TK_ERROR) == tokens.cend();
  }

  const Storage &Tokens() const { return tokens; }
  SeqKind Kind() const { return kind; }

  TokenValue Get(std::size_t idx) const { return tokens[idx]; }

  void Dump(std::ostream &os) const;

  const_iterator cbegin() const { return tokens.cbegin(); }
  const_iterator cend() const { return tokens.cend(); }

  const_iterator begin() const { return tokens.begin(); }
  const_iterator end() const { return tokens.end(); }

  const_reverse_iterator rbegin() const { return tokens.crbegin(); }
  const_reverse_iterator rend() const { return tokens.crend(); }

  void Insert(const_iterator pos, TokenValue v) { tokens.insert(pos, v); }
  void Erase(const_iterator b, const_iterator e) { tokens.erase(b, e); }

  template <class IT>
  void Insert(const_iterator pos, IT b, IT e) { tokens.insert(pos, b, e); }

  TokenValue Back() const { return tokens.back(); }

  std::size_t Size() const { return tokens.size(); }

private:
  Storage tokens;
  SeqKind kind;
};

class PatternPreprocessor {

  TokenSequence &seq;
  const char *pattern_;
  std::size_t idx_;
  bool error_;

  uint32_t glueId_;

  void Push(int32_t t) {
    seq.PushToken(t);
    if (t == TK_ERROR)
      error_ = true;
  }

  void Advance() { idx_++; }
  bool Done() const { return error_ || Cur() == '\0'; }
  char Cur() const { return pattern_[idx_]; }

  TokenSequence::const_reverse_iterator FindReBoundBackward() const;

  bool ParseNumber(int32_t& r);

  void ProcessChar();
  void ProcessDot();
  void ProcessClosure(char c);
  void ProcessEscaped();
  void ProcessOr();
  void ProcessParen();
  void ProcessCurves();

  bool NeedConcat() const {
    return !Done() && Cur() != ')' && Cur() != '|' && Cur() != '*' &&
           Cur() != '+' && Cur() != '?' && Cur() != '{';
  }

  constexpr static inline bool IsClosure(int32_t t) {
    return TK_STAR <= t && t <= TK_LAZY_QUEST;
  }

  inline uint32_t MakeGlueIndex() {
    return TK_GLUED_GROUP + glueId_++;
  }


public:
  PatternPreprocessor(const char *pattern, TokenSequence &s)
      : pattern_(pattern), seq(s), idx_(0), error_(false), glueId_(0) {}

  int32_t Process();
};

class Transformer {
protected:
  using Iterator = TokenSequence::const_iterator;

  TokenSequence &result;
  const TokenSequence &rawTokens;

  Iterator it, ie;

  bool ignoreParens;

  static bool IsOperator(int32_t t) { return t > ASCI_CHARACTERS; }
  static bool IsUnaryOperator(int32_t t) {
    return t == TK_STAR || t == TK_PLUS || t == TK_QUEST;
  }
  static bool IsBinaryOperator(int32_t t) {
    return t == TK_CONCAT || t == TK_OR;
  }

  void Push(int32_t t) {
    if (!ignoreParens || !(t == TK_RPAREN || t == TK_LPAREN))
      result.PushToken(t);
  }

  void PushOp(int32_t t) {
    assert(IsOperator(t));
    result.PushToken(t);
  }

  bool Done() const { return it == ie; }

  Transformer(const TokenSequence &raw, TokenSequence &r, bool ignore)
      : rawTokens(raw), result(r), it(raw.cbegin()), ie(raw.cend()),
        ignoreParens(ignore) {
    assert(raw.Kind() == TokenSequence::RAW);
  }
};

class RPNTransformer : protected Transformer {
  void TransformBinary(int32_t term);
  void TransformUnary();
  void TransformPrimary();

public:
  RPNTransformer(const TokenSequence &raw, TokenSequence &rpn, bool ignore = false)
      : Transformer(raw, rpn, ignore) {
    assert(rpn.Kind() == TokenSequence::RPN);
  }

  void Transform();
};

class PrefixTransformer : protected Transformer {
  void TransformBinary(int32_t term);
  void TransformUnary();
  void TransformPrimary();

public:
  PrefixTransformer(const TokenSequence &raw, TokenSequence &rpn)
      : Transformer(raw, rpn, false) {
    assert(rpn.Kind() == TokenSequence::PRE);
  }

  void Transform();
};

enum Opcodes : int32_t {
  OP_ASCI_CHARACTERS = 0xff,

  OP_SPLIT,
  OP_DOT,
  OP_MATCH
};

class State {
  State *outs[2];

  const int32_t op;
  const uint32_t idx;

  friend class Regex;

public:
  State(int32_t opcode, uint32_t i, State *out1 = nullptr,
        State *out2 = nullptr)
      : op(opcode), idx(i) {
    outs[0] = out1;
    outs[1] = out2;
  }

  int32_t Op() const { return op; }
  bool Match(int32_t t) const { return Op() == OP_DOT ? true : Op() == t; }

  uint32_t Idx() const { return idx; }

  State **out1p() { return &outs[0]; }
  State **out2p() { return &outs[1]; }

  State *out1() const { return outs[0]; }
  State *out2() const { return outs[1]; }

  void Dump(std::ostream &os) const;
};

class Regex {
  State *const start;
  std::size_t size;
  std::vector<State *> rpo;

  uint32_t RpoIdx(const State *s) const { return Size() - s->Idx() - 1; }
  void Walk(State *s, std::vector<State *> &mark);

public:
  State *Start() const { return start; }
  Regex(State *s, std::size_t sz) : start(s), size(sz), rpo(sz, nullptr) {
    Walk(s, rpo);
  }
  ~Regex();

  bool IsValid() const { return start != nullptr; }
  std::size_t Size() const { return size; }

  void Dump(std::ostream &os) const;
};

Regex compile(const char *pattern);

enum class VmOpcode {
  BC_CHAR,
  BC_SPLIT,
  BC_MATCH,
  BC_DOT,
  BC_JMP,
  BC_SAVE,
  BC_CAPTURE,
};

struct Insn {
  VmOpcode opcode;
  union {
    int32_t c;
    uint32_t id;
    uint32_t next[2];
  };

  bool operator==(const Insn &other) const {
    if (opcode != other.opcode)
      return false;

    switch (opcode) {
    case VmOpcode::BC_CHAR:
      return c == other.c;
    case VmOpcode::BC_SAVE:
    case VmOpcode::BC_CAPTURE:
      return id == other.id;
    case VmOpcode::BC_SPLIT:
    case VmOpcode::BC_JMP:
      return next[0] == other.next[0] && next[1] == other.next[1];
    default:
      return true;
    }
  }

  void Dump(std::ostream &os) const;
};

static_assert(std::is_trivial_v<Insn>);

class VmRegex {
  using InsnVector = std::vector<Insn>;
  const InsnVector insns;
  const std::string pattern;
  const std::size_t groupCount;

public:
  VmRegex(InsnVector &ins, const char *p, std::size_t gc) : insns(std::move(ins)), pattern(p), groupCount(gc) {}
  VmRegex() : groupCount(0) {}

  std::size_t Size() const { return insns.size(); }
  std::size_t GroupCount() const { return groupCount; }

  const InsnVector &Insns() const { return insns; }

  const Insn &operator[](uint32_t idx) const { return insns[idx]; }

  void Dump(std::ostream &os) const;
};

VmRegex compileVmRpn(const char *pattern);
VmRegex compileVmPre(const char *pattern);

class VmMatcher {
  const VmRegex& regex;

  struct Capture {
    int32_t begin, end;
  };

  static_assert(std::is_trivial_v<Capture>);

  using Captures = std::vector<Capture>;

  struct Thread {
    Captures captures;
    uint32_t pc;
    // uint32_t ptr;
  };

  Captures captures;

  using ThreadList = std::vector<Thread>;

  ThreadList list1;
  ThreadList list2;

  ThreadList* nlist;
  ThreadList* clist;

  void InitMatch();

public:
  VmMatcher(const VmRegex& re) : regex(re) {
    list1.reserve(re.Size());
    list2.reserve(re.Size());
  }


  const Captures& CGroups() const { return captures; }

  bool Match(const char *str);

};

class Matcher {
protected:
  using StateList = std::vector<State *>;
  StateList l1, l2;

  StateList *current;
  StateList *next;

  uint32_t curIdx;

  Regex &regex;
  std::vector<uint32_t> stepSet;

  void AddState(StateList *l, State *s);

  void SetStartState();
  void AddNextState(State *s);
  void Step(char c);
  bool IsMatched();

  void Swap();

  bool CheckStep(const State *s) const { return stepSet[s->Idx()] == curIdx; }
  void MarkStep(const State *s) { stepSet[s->Idx()] = curIdx; }

public:
  Matcher(Regex &re) : regex(re), current(nullptr), next(nullptr), curIdx(0) {
    stepSet.resize(regex.Size(), curIdx);
  }
  virtual ~Matcher() {}

  virtual bool Match(const std::string &str);
};

class DFAMatcher : public Matcher {
  class DFAState {
  public:
    DFAState *next[0xff] = {};
    DFAState *left = nullptr;
    DFAState *right = nullptr;
    StateList list;
  };

  DFAState *dstart;

  DFAState *StartState();
  DFAState *NextState(DFAState *d, char c);
  DFAState *DState(StateList &l);

  static int CompareLists(const StateList &l, const StateList &r);

public:
  DFAMatcher(Regex &re) : Matcher(re), dstart(nullptr) {}

  bool Match(const std::string &str) override;
};
