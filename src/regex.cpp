
#include <regex.hpp>
#include <assert.h>
#include <limits>

#include <iostream>

// return 'true' if error occured
bool PatternPreprocessor::ParseNumber(int32_t& r) {
  assert(std::isdigit(Cur()));

  char tmp[32] = { 0 };
  int32_t i = 0;
  while (i < std::size(tmp)) {
    if (!std::isdigit(Cur())) break;
    tmp[i++] = Cur();
    Advance();
  }

  if (i == std::size(tmp)) {
    // Too long
    std::cout << "Too LONG: " << tmp << std::endl;
    Push(TK_ERROR);
    return true;
  }
  tmp[i] = '\0';

  int32_t n = std::atoi(tmp);
  if (n > std::numeric_limits<uint8_t>::max()) {
    // Too big
    std::cout << "Too BIG: " << n << std::endl;
    Push(TK_ERROR);
    return true;
  }

  r = n;
  return false;
}

void PatternPreprocessor::ProcessCurves() {
  assert(Cur() == '{');

  Advance();

  // re{4} -> re.re.re.re
  // {4,}  -> re.re.re.re+
  // {4,6} -> re.re.re.re.re?.re?
  // {,6}  -> re?.re?.re?.re?.re?.re?


  int32_t b = -1, e = -1;

  if (std::isdigit(Cur())) {
    if (ParseNumber(b)) {
      return;
    }
  }

  bool twoparts = false;

  if (Cur() == ',') {
    twoparts = true;

    Advance();

    if (std::isdigit(Cur())) {
      if (ParseNumber(e)) {
        return;
      }
    } else if (Cur() != '}') {
      std::cout << "Ill formed: {..,XXX} '" << Cur() << "'" << std::endl;
      Push(TK_ERROR);
      return;
    }
  }

  if (Cur() != '}') {
    // ill-formed regex
    std::cout << "Ill formed: missed } " << std::endl;
    Push(TK_ERROR);
    return;
  }

  // consule '}'
  Advance();

  if (b == -1 && e == -1) {
    // ill-formed regex
    std::cout << "Ill formed: { } " << std::endl;
    Push(TK_ERROR);
    return;
  }

  if (b >= 0 && e >= 0 && e < b) {
    Push(TK_ERROR);
    std::cout << "Ill formed: " << b << ">" << e << std::endl;
    return;
  }

  if (seq.Back() > TK_REPETABLES) {
    std::cout << "Ill formed: non-repeatable followed by rep: " << seq.Back() << std::endl;
    // token is unrepetable
    Push(TK_ERROR);
    return;
  }


  auto tokenbound = FindReBoundBackward();

  auto reSize = tokenbound - seq.rbegin();
  auto reStart = seq.rend() - tokenbound;

  auto begin = seq.cbegin() + reStart;
  auto end = begin + reSize;

  std::vector re(begin, end);

  if (re[0] == TK_LPAREN) {
    re.insert(re.begin() + 1, MakeGlueIndex());
  }

  seq.Erase(begin, end);

  bool unbound = twoparts && e < 0;
  int32_t hards = b >= 0 ? b : 0;
  int32_t softs = b >= 0 ? e - b : e - 0;

  std::cout << "UNBOUND: " << (unbound ? "TRUE" : "FALSE") << std::endl;
  std::cout << "HARDS: " << hards << std::endl;
  std::cout << "softs: " << softs << std::endl;

  while (hards > 0) {
    seq.Insert(seq.cbegin() + seq.Size(), re.cbegin(), re.cend());
    --hards;
    if (hards > 0) {
      Push(TK_CONCAT);
    }
  }

  if (unbound) {
    assert(softs <= 0);
    // {b,}
    Push(TK_PLUS);
  } else if (e > 0 && b > 0) {
    Push(TK_CONCAT);
  }

  while (softs > 0) {
    seq.Insert(seq.cbegin() + seq.Size(), re.cbegin(), re.cend());
    --softs;
    Push(TK_QUEST);
    if (softs > 0) {
      Push(TK_CONCAT);
    }
  }
}

TokenSequence::const_reverse_iterator PatternPreprocessor::FindReBoundBackward() const {

  auto it = seq.rbegin();
  auto ie = seq.rend();

  int32_t tk = *it;

  if (tk < ASCI_CHARACTERS || tk == TK_DOT) {
    // Single Char
    return ++it;
  }

  if (tk == TK_RPAREN) {
    // parened RE, found open part
    int32_t cnt = 0;

    while (it != ie) {
      int32_t tk2 = *it;
      if (tk2 == TK_RPAREN) {
        // Assume parens are balanced
        ++cnt;
      }
      if (tk2 == TK_LPAREN) {
        --cnt;
        if (cnt == 0) return ++it;
      }
      ++it;
    }

    assert(0 && "Unbalanced parens, WTF?!");
  }

  assert(0);

  return it;
}

void PatternPreprocessor::ProcessChar() {
  Push(Cur());
  Advance();
}

void PatternPreprocessor::ProcessEscaped() {
  assert(Cur() == '\\');
  Advance();

  int32_t c = 0;

  switch (Cur()) {
  case '\\': c = '\\'; break;
  case '*': c = '*'; break;
  case '+': c = '+'; break;
  case '(': c = '('; break;
  case ')': c = ')'; break;
  case '|': c = '|'; break;
  case '?': c = '?'; break;
  case '.': c = '.'; break;
  default: c = TK_ERROR; break;
  }

  Push(c);
  Advance();
}

void PatternPreprocessor::ProcessClosure(char c) {
  assert(Cur() == c);
  int32_t t = -1;
  switch (c) {
  case '*': t = TK_STAR; break;
  case '+': t = TK_PLUS; break;
  case '?': t = TK_QUEST; break;
  }
  assert(t != -1);
  Push(t);
  Advance();
}

void PatternPreprocessor::ProcessParen() {

  assert(Cur() == '(');
  Push(TK_LPAREN);

  Advance();

  int32_t r = Process();

  if (r != ')') {
    Push(TK_ERROR);
  } else {
    Push(TK_RPAREN);
  }

  Advance();
}


void PatternPreprocessor::ProcessOr() {
  assert(Cur() == '|');
  Push(TK_OR);
  Advance();
}

void PatternPreprocessor::ProcessDot() {
  assert(Cur() == '.');
  Push(TK_DOT);
  Advance();
}

int32_t PatternPreprocessor::Process() {

  bool concat = false;

  while (!Done()) {
    char c = Cur();

    concat = true;

    switch (c) {
    case '(':
      ProcessParen();
      break;
    case ')':
      return ')';
    case '|':
      ProcessOr();
      concat = false;
      break;
    case '*':
    case '+':
    case '?':
      ProcessClosure(Cur());
      break;
    case '.':
      ProcessDot();
      break;
    case '\\':
      ProcessEscaped();
      break;
    case '{':
      ProcessCurves();
      break;
    default:
      ProcessChar();
      break;
    }

    if (concat && NeedConcat()) {
      Push(TK_CONCAT);
    }
  }

  Push(TK_EOF);

  return '\0';
}


void TokenSequence::Dump(std::ostream& os) const {
  for (auto t: Tokens()) {
    if (t < ASCI_CHARACTERS) os << static_cast<char>(t);
    else {
      switch (t) {
      case TK_ERROR: os << "<ERROR>"; break;
      case TK_CONCAT: os << "<++>"; break;
      case TK_OR: os << "<|>"; break;
      case TK_DOT: os << "<.>"; break;
      case TK_STAR: os << "<*>"; break;
      case TK_PLUS: os << "<+>"; break;
      case TK_QUEST: os << "<?>"; break;
      case TK_LPAREN: os << "<((>"; break;
      case TK_RPAREN: os << "<))>"; break;
      case TK_EOF: os << "<EOF>"; break;
      default: os << "<#" << (t - TK_GLUED_GROUP) << ">"; break;
      }
    }
  }
}


// a|b -> ab| -> |ab
// a.b -> ab. -> .ab
// a? -> a? -> ?a
// a* -> a* -> *a
// a+ -> a+ -> +a
// (a) -> (a) -> (a)

void RPNTransformer::TransformPrimary() {
  int32_t t = *it++;

  if (t == TK_LPAREN) {
    Push(TK_LPAREN);
    if (*it > TK_REAL_TOKENS) {
      Push(*it++);
    }
    TransformBinary(TK_RPAREN);
    assert(*it == TK_RPAREN);
    Push(TK_RPAREN);
    ++it;
  } else {
    Push(t);
  }
}

void RPNTransformer::TransformUnary() {
  TransformPrimary();
  while (!Done() && IsUnaryOperator(*it)) {
    PushOp(*it++);
  }
}

void RPNTransformer::TransformBinary(int32_t term) {
  TransformUnary();

  while (!Done() && *it != term) {
    int32_t op = *it++;
    assert(IsOperator(op));

    TransformUnary();
    PushOp(op);
  }
}

void RPNTransformer::Transform() {
  if (rawTokens.Check()) {
    TransformBinary(TK_EOF);
    if (*it == TK_EOF) {
      Push(TK_EOF);
      ++it;
    }
  } else {
    Push(TK_ERROR);
    it = ie;
  }
  assert(Done());
}

void PrefixTransformer::TransformPrimary() {
  int32_t t = *it++;

  if (t == TK_LPAREN) {
    Push(TK_LPAREN);
    if (*it > TK_REAL_TOKENS) {
      Push(*it++);
    }
    TransformBinary(TK_RPAREN);
    assert(*it == TK_RPAREN);
    Push(TK_RPAREN);
    ++it;
  } else {
    Push(t);
  }
}

void PrefixTransformer::TransformUnary() {
  auto pos = result.Size();
  TransformPrimary();
  // a?+* -> (((a?)+)*) -> (*(+(?a)) -> *+?a
  while (!Done() && IsUnaryOperator(*it)) {
    result.Insert(result.cbegin() + pos, *it++);
  }
}

void PrefixTransformer::TransformBinary(int32_t term) {
  auto pos = result.Size();
  TransformUnary();

  // a | b . c & d -> (((a | b) . c) & d) -> (&(.(|ab)c)d) -> &.|abcd
  while (!Done() && *it != term) {
    int32_t op = *it++;
    assert(IsOperator(op));
    result.Insert(result.cbegin() + pos, op);

    TransformUnary();
  }
}

void PrefixTransformer::Transform() {
  if (rawTokens.Check()) {
    TransformBinary(TK_EOF);
    if (*it == TK_EOF) {
      Push(TK_EOF);
      ++it;
    }
  } else {
    Push(TK_ERROR);
    it = ie;
  }
  assert(Done());
}


void Regex::Walk(State* s, std::vector<State*>& visited) {
  if (s == nullptr) return;
  if (visited[RpoIdx(s)] != nullptr) return;

  visited[RpoIdx(s)] = s;

  Walk(s->out1(), visited);
  Walk(s->out2(), visited);
}

void Regex::Dump(std::ostream& os) const {
  os << " ---==== Regex ====---" << std::endl;

  for (auto s : rpo) {
    s->Dump(os); os << std::endl;
  }

  os << " ---==== ^^^^^ ====---" << std::endl;
}

Regex::~Regex() {
  for (auto s : rpo) {
    delete s;
  }
}

void Insn::Dump(std::ostream& os) const {
  switch (opcode) {
  case VmOpcode::BC_MATCH:   os << "MATCH"; break;
  case VmOpcode::BC_DOT:     os << "DOT"; break;
  case VmOpcode::BC_SAVE:    os << "SAVE     " << id; break;
  case VmOpcode::BC_CAPTURE: os << "CAPTURE  " << id; break;
  case VmOpcode::BC_CHAR:    os << "CHAR     '" << static_cast<char>(c) << "'"; break;
  case VmOpcode::BC_SPLIT:   os << "SPLIT    " << next[0] << ", " << next[1]; break;
  case VmOpcode::BC_JMP:     os << "JMP      " << next[0]; break;
  }
}

void VmRegex::Dump(std::ostream& os) const {
  os << " --- ===== Vm Regex '" << pattern << "' ===== ---"; os << std::endl;
  for (uint32_t idx = 0; idx < insns.size(); ++idx) {
    os << "[" << idx << "] \t";
    insns[idx].Dump(os); os << std::endl;

  }
  os << " --- ===== ^^^^^^^^ ===== ---"; os << std::endl;
}

