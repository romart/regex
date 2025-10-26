
#include <regex.hpp>
#include <assert.h>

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
      default: assert(0); break;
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

