#pragma once

#include <vector>
#include <stdint.h>
#include <algorithm>
#include <ostream>
#include <stack>
#include <assert.h>

enum Token : int32_t {

  ASCI_CHARACTERS = 0xff,

  TK_DOT,

  TK_CONCAT,
  TK_OR,

  TK_STAR,
  TK_PLUS,
  TK_QUEST,

  TK_LPAREN,
  TK_RPAREN,

  TK_EOF,

  TK_ERROR,

};

class TokenSequence {

public:

  using TokenValue = int32_t;
  using Storage = std::vector<TokenValue>;
  using iterator = Storage::iterator;
  using const_iterator = Storage::const_iterator;

  enum SeqKind {
    RAW,
    RPN,
  };

  TokenSequence(SeqKind k) : kind(k) {}

  void PushToken(TokenValue t) { tokens.push_back(t); }

  bool Check() const {
    return std::find(tokens.cbegin(), tokens.cend(), TK_ERROR) == tokens.cend();
  }

  const Storage& Tokens() const { return tokens; }
  SeqKind Kind() const { return kind; }

  TokenValue Get(std::size_t idx) const { return tokens[idx]; }

  void Dump(std::ostream& os) const;

  const_iterator cbegin() const { return tokens.cbegin(); }
  const_iterator cend() const { return tokens.cend(); }

  const_iterator begin() const { return tokens.begin(); }
  const_iterator end() const { return tokens.end(); }

private:
  Storage tokens;
  SeqKind kind;
};

class PatternPreprocessor {

  TokenSequence& seq;
  const char* pattern_;
  std::size_t idx_;
  bool error_;

  void Push(int32_t t) {
    seq.PushToken(t);
    if (t == TK_ERROR) error_ = true;
  }

  void Advance() { idx_++; }
  bool Done() const { return error_ || Cur() == '\0'; }
  char Cur() const { return pattern_[idx_]; }

  void ProcessChar();
  void ProcessDot();
  void ProcessClosure(char c);
  void ProcessEscaped();
  void ProcessOr();
  void ProcessParen();

  bool NeedConcat() const {
    return !Done() && Cur() != ')' && Cur() != '|' && Cur() != '*' && Cur() != '+' && Cur() != '?';
  }
public:
  PatternPreprocessor(const char *pattern, TokenSequence& s) : pattern_(pattern), seq(s), idx_(0), error_(false) {}

  int32_t Process();
};


class RPNTransformer {
  using Iterator = TokenSequence::const_iterator;

  TokenSequence& RPNtokens;
  const TokenSequence& rawTokens;

  Iterator it, ie;

  std::stack<int32_t> stack;

  static bool IsOperator(int32_t t) { return t > ASCI_CHARACTERS; }
  static bool IsUnaryOperator(int32_t t) { return t == TK_STAR || t == TK_PLUS || t == TK_QUEST; }
  static bool IsBinaryOperator(int32_t t) { return t == TK_CONCAT || t == TK_OR; }

  void Push(int32_t t) {
    RPNtokens.PushToken(t);
  }

  void PushOp(int32_t t) {
    assert(IsOperator(t));
    RPNtokens.PushToken(t);
  }

  bool Done() const { return it == ie; }

  void TransformBinary(int32_t term);
  void TransformUnary();
  void TransformPrimary();

public:

  RPNTransformer(const TokenSequence& raw, TokenSequence& rpn) : rawTokens(raw), RPNtokens(rpn), it(raw.cbegin()), ie(raw.cend()) {
    assert(raw.Kind() == TokenSequence::RAW);
    assert(rpn.Kind() == TokenSequence::RPN);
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
  State* outs[2];

  const int32_t op;
  const uint32_t idx;

  friend class Regex;
public:
  State(int32_t opcode, uint32_t i, State* out1 = nullptr, State* out2 = nullptr) : op(opcode), idx(i) {
    outs[0] = out1;
    outs[1] = out2;
  }

  int32_t Op() const { return op; }
  bool Match(int32_t t) const { return Op() == OP_DOT ? true : Op() == t; }

  uint32_t Idx() const { return idx; }

  State** out1p() { return &outs[0]; }
  State** out2p() { return &outs[1]; }

  State* out1() const { return outs[0]; }
  State* out2() const { return outs[1]; }

  void Dump(std::ostream& os) const;
};

class Regex {
  State* const start;
  std::size_t size;
  std::vector<State*> rpo;

  uint32_t RpoIdx(const State* s) const { return Size() - s->Idx() - 1; }
  void Walk(State* s, std::vector<State*>& mark);
public:

  State* Start() const { return start; }
  Regex(State* s, std::size_t sz) : start(s), size(sz), rpo(sz, nullptr) {
    Walk(s, rpo);
  }
  ~Regex();

  bool IsValid() const { return start != nullptr; }
  std::size_t Size() const { return size; }

  void Dump(std::ostream& os) const;
};


Regex compile(const char* pattern);


class Matcher {
protected:
  using StateList = std::vector<State*>;
  StateList l1, l2;

  StateList *current;
  StateList *next;

  uint32_t curIdx;


  Regex& regex;
  std::vector<uint32_t> stepSet;

  void AddState(StateList* l, State* s);

  void SetStartState();
  void AddNextState(State* s);
  void Step(char c);
  bool IsMatched();


  void Swap();

  bool CheckStep(const State* s) const { return stepSet[s->Idx()] == curIdx; }
  void MarkStep(const State* s) { stepSet[s->Idx()] = curIdx; }

public:

  Matcher(Regex& re) : regex(re), current(nullptr), next(nullptr), curIdx(0) {
    stepSet.resize(regex.Size(), curIdx);
  }
  virtual ~Matcher() {}

  virtual bool Match(const std::string& str);

};

class DFAMatcher : public Matcher {
  class DFAState {
  public:
    DFAState* next[0xff] = { };
    DFAState* left = nullptr;
    DFAState* right = nullptr;
    StateList list;
  };

  DFAState* dstart;

  DFAState* StartState();
  DFAState* NextState(DFAState* d, char c);
  DFAState* DState(StateList& l);

  static int CompareLists(const StateList& l, const StateList& r);

public:

  DFAMatcher(Regex& re) : Matcher(re), dstart(nullptr) {}

  bool Match(const std::string& str) override;
};


