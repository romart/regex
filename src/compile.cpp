
#include <regex.hpp>
#include <unistd.h>
#include <iostream>


class ArrowList {
  State** outp;
  ArrowList* next;

public:
  ArrowList(State **p) : outp(p), next(nullptr) {}

  void Patch(State *p) {
    assert(*outp == nullptr);
    *outp = p;
    if (next != nullptr) next->Patch(p);
  }

  ArrowList Append(ArrowList& other) {
    ArrowList result(*this);
    ArrowList *tmp = &result;

    while (tmp->next != nullptr) tmp = tmp->next;

    tmp->next = &other;
    return result;
  }
};


constexpr std::size_t align_up(std::size_t size, std::size_t alignment) noexcept {
    static_assert(sizeof(std::size_t) == sizeof(uintptr_t), "Unexpected size type");
    // alignment must be non-zero and power of two
    return (size + alignment - 1) & ~(alignment - 1);
}

class Arena {
  struct Chunk {
    Chunk* next;
    uint8_t* base;
    uint8_t* cur;
    std::size_t size;

    Chunk(std::size_t s, Chunk* n) : size(s), next(n) {
      base = cur = reinterpret_cast<uint8_t*>(malloc(s));
    }

    ~Chunk() {
      free(base);
      base = cur = nullptr;
      size = 0;
      next = nullptr;
    }

    void Update(uint8_t* p) { cur = p; }

    uint8_t* Begin() const { return base; }
    uint8_t* Cur() const { return base; }
    uint8_t* End() const { return base + size; }
    std::size_t Size() const { return size; }
    std::size_t Free() const { return End() - Cur(); }
    uint8_t* Alloc(std::size_t s) {
      assert(s <= Free());
      uint8_t* r = Cur();
      Update(r + s);
      return r;
    }
  };

  Chunk* chunks;
  std::size_t blockSize;

  Chunk* NewChunk() {
    Chunk* n = new Chunk(blockSize, chunks);
    chunks = n;
    return n;
  }

  Chunk* FindChunk(std::size_t s) {
    Chunk* chunk = chunks;
    while (chunk != nullptr) {
      if (chunk->Free() <= s) return chunk;
      chunk = chunk->next;
    }
    return NewChunk();
  }

  void Release() {
    Chunk* chunk = chunks;
    while (chunk != nullptr) {
      Chunk* next = chunk->next;
      delete chunk;
      chunk = next;
    }
    chunks = nullptr;
  }

public:
  Arena(std::size_t bs) : blockSize(align_up(bs, _SC_PAGE_SIZE)), chunks(nullptr) {}
  ~Arena() {
    Release();
  }

  uint8_t* Allocate(std::size_t s) {
    if (s > blockSize) assert(0 && "Support big chunks if needed");
    Chunk* c = FindChunk(s);
    assert(c != nullptr);
    return c->Alloc(s);
  }
};

class Fragment {
  State *start;

  ArrowList outs;

public:
  Fragment(State *s) : start(s), outs(nullptr) {}
  Fragment(State *s, State** outp) : start(s), outs(outp) {}
  Fragment(State *s, ArrowList os) : start(s), outs(os) {}

  State* Start() const { return start; }

  ArrowList& Outs() { return outs; }

  void Patch(State *s) { outs.Patch(s); }

  static void* operator new(std::size_t size, Arena& a) {
    return a.Allocate(size);
  }
};



class BcCompiler {
  std::vector<uint32_t> stack;
  std::vector<Insn>& sequence;
  std::vector<uint32_t> gluedIds;
  std::stack<uint32_t> groupStack;
  TokenSequence::const_iterator it;

  uint32_t gid;

  uint32_t Pop() {
    uint32_t t = stack.back();
    stack.pop_back();
    return t;
  }

  uint32_t Top() const {
    return stack.back();
  }

  void Push(uint32_t pc) {
    stack.push_back(pc);
  }

  uint32_t AddInsn(Insn insn) {
    uint32_t idx = sequence.size();
    sequence.push_back(insn);
    return idx;
  }

  uint32_t PushInsn(Insn insn) {
    Push(AddInsn(insn));
    return Top();
  }

  uint32_t Size() const { return sequence.size(); }

  void Relocate(uint32_t from, int32_t diff);

  void Dump(const char * mark, std::ostream& os) const;

  Insn& get(uint32_t pos) { return sequence[pos]; }

  uint32_t compileBinary();
  uint32_t compileUnary();
  uint32_t compilePrimary();
public:
  BcCompiler(std::vector<Insn>& insns) : sequence(insns), gid(0) {}

  std::size_t GroupCount() const { return gid; }

  void compileRpn(const TokenSequence &pattern);
  void compilePre(const TokenSequence &pattern);
};

void BcCompiler::Dump(const char *mark, std::ostream& os) const {
  os << "---- COMPILATION DUMP ---- " << mark << std::endl;
  for (uint32_t idx = 0; idx < sequence.size(); ++idx) {
    os << "[" << idx << "] \t";
    sequence[idx].Dump(os); os << std::endl;
  }
  os << "---- ^^^^^^^^^^^^^^^^ ----" << std::endl;
}

void BcCompiler::Relocate(uint32_t from, int32_t diff) {
  assert(from < sequence.size());

  for (auto& ins : sequence) {
    switch (ins.opcode) {
    case VmOpcode::BC_SPLIT:
      if (ins.next[1] > from) {
          ins.next[1] += diff;
      }
      [[fallthrough]];
    case VmOpcode::BC_JMP:
      if (ins.next[0] > from) {
          ins.next[0] += diff;
      }
      break;
    default:
      break;
    }
  }

  for (auto& idx : stack) {
    if (idx > from) idx += diff;
  }
}

void BcCompiler::compileRpn(const TokenSequence& pattern) {
  assert(pattern.Kind() == TokenSequence::RPN);

  uint32_t l1, l2, l3, j;
  uint32_t n1, n2;
  uint32_t ggid = 0;

  AddInsn({.opcode = VmOpcode::BC_SAVE, .id = ggid});
  groupStack.push(ggid++);

  for (auto it = pattern.cbegin(); it != pattern.cend(); ++it) {
    int32_t opcode = *it;
    bool lazy = false;
    switch (opcode) {
    case TK_CONCAT:
      l2 = Pop();
      // l1 = Pop();
      // Push(l1);
      break;
    case TK_LAZY_STAR:
      lazy = true;
    case TK_STAR:
      // l2 = Pop();
      l2 = Top();
      // Dump("STAR B", std::cout);
      sequence.insert(sequence.cbegin() + l2, {.opcode = VmOpcode::BC_SPLIT});
      Relocate(l2, +1);
      AddInsn({.opcode = VmOpcode::BC_JMP, .next = {l2, 0}});

      n1 = l2 + 1;
      n2 = sequence.size();
      if (lazy) std::swap(n1, n2);

      sequence[l2].next[0] = n1;
      sequence[l2].next[1] = n2;
      // Dump("STAR A", std::cout);
      // Push(l2);
      break;
    case TK_LAZY_PLUS:
      lazy = true;
    case TK_PLUS:
      n1 = Top();
      // n1 = Pop();

      l2 = AddInsn({.opcode = VmOpcode::BC_SPLIT});
      n2 = sequence.size();
      if (lazy) std::swap(n1, n2);

      sequence[l2].next[0] = n1;
      sequence[l2].next[1] = n2;

      // Dump("PLUS", std::cout);
      // Push(l1);
      break;
    case TK_LAZY_QUEST:
      lazy = true;
    case TK_QUEST: {
      // l1 = Pop();
      n1 = l1 = Top();

      sequence.insert(sequence.cbegin() + l1, {.opcode = VmOpcode::BC_SPLIT, .next = {n1, n2}});
      Relocate(l1, +1);

      n2 = l2 = sequence.size();

      if (lazy) std::swap(n1, n2);
      sequence[l1].next[0] = n1;
      sequence[l1].next[1] = n2;
      // Push(l1);
      break;
    }
    case TK_OR:
      Dump("OR B", std::cout);
      l2 = Pop();
      l1 = Pop();
      std::cout << "L1: " << l1 << std::endl;
      std::cout << "L2: " << l2 << std::endl;
      // l1 = Top();
      sequence.insert(sequence.cbegin() + l1, {.opcode = VmOpcode::BC_SPLIT});
      Relocate(l1, +1);
      sequence[l1].next[0] = l1 + 1;
      Dump("OR R", std::cout);
      // sequence[l1].next[0] = l1 + 1;
      // l2 = sequence[l1].next[1];
      j = sequence.size();
      sequence.insert(sequence.cbegin() + l2 + 1, {.opcode = VmOpcode::BC_JMP, .next = {j, 0}});
      Relocate(l2, +1);
      sequence[l1].next[1] = l2 + 2;
      // j = sequence.size();
      // sequence[l2].next[0] = j;
      // l1 = sequence[l1].next[0];

      Dump("OR A", std::cout);
      Push(l1);
      break;
    case TK_EOF:
      Pop();
      assert(groupStack.top() == 0);
      AddInsn({.opcode = VmOpcode::BC_CAPTURE, .id = groupStack.top()});
      groupStack.pop();

      assert(groupStack.empty());
      assert(stack.empty());

      AddInsn({.opcode = VmOpcode::BC_MATCH});
      return;
    case TK_DOT:
      PushInsn({.opcode = VmOpcode::BC_DOT});
      break;
    default:
      PushInsn({.opcode = VmOpcode::BC_CHAR, .c = opcode});
      break;
    case TK_LPAREN: {
      int32_t next = *(it + 1);
      uint32_t g = 0;
      // Pop();
      if (next > TK_REAL_TOKENS) {
        uint32_t glueId = next - TK_GLUED_GROUP;
        ++it;
        assert(glueId <= gluedIds.size());
        if (glueId == gluedIds.size()) {
          gluedIds.push_back(ggid++);
        }
        g = gluedIds[glueId];
      } else {
        g = ggid++;
      }
      PushInsn({.opcode = VmOpcode::BC_SAVE, .id = g});
      groupStack.push(g);
      break;
    }
    case TK_RPAREN:
      // Dump("RPAREN", std::cout);
      Pop(); // regex
      // l1 = Pop(); // SAVE
      AddInsn({.opcode = VmOpcode::BC_CAPTURE, .id = groupStack.top()});
      // Push(l1);
      groupStack.pop();
      break;
    case TK_ERROR:
      assert(0);
      break;
    }
  }

  assert(0);
}

void BcCompiler::compilePre(const TokenSequence& pattern) {
  assert(pattern.Kind() == TokenSequence::PRE);
  it = pattern.cbegin();

  AddInsn({.opcode = VmOpcode::BC_SAVE, .id = gid});
  groupStack.push(gid++);

  compileBinary();

  assert(groupStack.top() == 0);
  AddInsn({.opcode = VmOpcode::BC_CAPTURE, .id = groupStack.top()});
  groupStack.pop();

  assert(groupStack.empty());
  assert(*it == TK_EOF);

  AddInsn({.opcode = VmOpcode::BC_MATCH});
  ++it;
  assert(it == pattern.cend());
}

// (|(|ab)c)

uint32_t BcCompiler::compileBinary() {
  uint32_t pos = Size();

  uint32_t l1, l2, l3, j;
  switch (*it) {
  case TK_OR:
    ++it;
    l1 = AddInsn({.opcode = VmOpcode::BC_SPLIT});
    l2 = compileBinary();
    j = AddInsn({.opcode = VmOpcode::BC_JMP});
    l3 = compileBinary();

    get(l1).next[0] = l2;
    get(l1).next[1] = l3;
    get(j).next[0] = Size();
    get(j).next[1] = 0;

    return pos;
  case TK_CONCAT:
    ++it;
    l2 = compileBinary();
    l3 = compileBinary();
    return pos;
  default:
    return compileUnary();
  }
}

uint32_t BcCompiler::compileUnary() {
  uint32_t pos = Size();
  bool lazy = false;

  uint32_t l1, l2, l3, j;
  uint32_t n1, n2;
  switch (*it) {
  case TK_LAZY_STAR:
    lazy = true;
  case TK_STAR:
    ++it;
    l1 = AddInsn({.opcode = VmOpcode::BC_SPLIT});
    l2 = compileUnary();
    j = AddInsn({.opcode = VmOpcode::BC_JMP, .next = {l1, 0}});

    n1 = l2;
    n2 = Size();
    if (lazy) std::swap(n1, n2);

    get(l1).next[0] = n1;
    get(l1).next[1] = n2;

    return pos;
  case TK_LAZY_PLUS:
    lazy = true;
  case TK_PLUS:
    ++it;
    l1 = compileUnary();
    l2 = AddInsn({.opcode = VmOpcode::BC_SPLIT});

    n1 = l1;
    n2 = Size();

    if (lazy) std::swap(n1, n2);

    get(l2).next[0] = n1;
    get(l2).next[1] = n2;

    return pos;

  case TK_LAZY_QUEST:
    lazy = true;
  case TK_QUEST:
    ++it;
    j = AddInsn({.opcode = VmOpcode::BC_SPLIT});
    l1 = compileUnary();

    n1 = l1; n2 = Size();

    if (lazy) std::swap(n1, n2);

    get(j).next[0] = n1;
    get(j).next[1] = n2;

    return pos;

  default:
    return compilePrimary();
  }
}

uint32_t BcCompiler::compilePrimary() {
  uint32_t pos = Size();
  int32_t t = *it;
  uint32_t l;
  uint32_t g = 0;

  switch (t) {
  case TK_LPAREN:
    ++it;
    if (*it > TK_REAL_TOKENS) {
      uint32_t glueId = *it - TK_GLUED_GROUP;
      ++it;
      assert(glueId <= gluedIds.size());
      if (glueId == gluedIds.size()) {
        gluedIds.push_back(gid++);
      }
      g = gluedIds[glueId];
    } else {
      g = gid++;
    }
    AddInsn({.opcode = VmOpcode::BC_SAVE, .id = g});
    groupStack.push(g);
    l = compileBinary();
    assert(*it == TK_RPAREN);
    ++it;
    AddInsn({.opcode = VmOpcode::BC_CAPTURE, .id = groupStack.top()});
    groupStack.pop();
    return pos;

  case TK_DOT:
    ++it;
    return AddInsn({.opcode = VmOpcode::BC_DOT});

  default:
    ++it;
    return AddInsn({.opcode = VmOpcode::BC_CHAR, .c = t});

  case TK_EOF:
    return pos;
  case TK_RPAREN:
    assert(0);
    return -1;
  case TK_ERROR:
    assert(0);
    return -1;
  }
}

VmRegex compileVmRpn(const char* pattern) {
  TokenSequence raw(TokenSequence::RAW);

  PatternPreprocessor(pattern, raw).Process();
  if (!raw.Check()) return {};

  TokenSequence pre(TokenSequence::RPN);
  RPNTransformer(raw, pre).Transform();
  // pre.Dump(std::cout); std::cout << std::endl;

  std::vector<Insn> insns;
  BcCompiler compiler(insns);
  compiler.compileRpn(pre);

  return { insns, pattern, compiler.GroupCount() };
}

VmRegex compileVmPre(const char* pattern) {
  TokenSequence raw(TokenSequence::RAW);

  PatternPreprocessor(pattern, raw).Process();
  if (!raw.Check()) return {};

  TokenSequence pre(TokenSequence::PRE);
  PrefixTransformer(raw, pre).Transform();
  // pre.Dump(std::cout); std::cout << std::endl;

  std::vector<Insn> insns;
  BcCompiler compiler(insns);
  compiler.compilePre(pre);

  return { insns, pattern, compiler.GroupCount() };
}

class Compiler {
  std::stack<Fragment *> stack;
  Arena arena;
  std::size_t index;

  inline Fragment* Pop() {
    Fragment* r = stack.top();
    stack.pop();
    return r;
  }

  inline void Push(Fragment *f) {
    stack.push(f);
  }

public:
  Compiler() : arena(4096), index(0) {}
  State* compile(const TokenSequence &pattern);
  std::size_t NodeCount() const { return index; }
};

State* Compiler::compile(const TokenSequence& pattern) {
  assert(pattern.Kind() == TokenSequence::RPN);

  State* s = nullptr;
  Fragment *f1, *f2;

  for (auto opcode : pattern) {
    switch (opcode) {
    case TK_CONCAT:
      f2 = Pop();
      f1 = Pop();
      f1->Patch(f2->Start());
      Push(new (arena) Fragment(f1->Start(), f2->Outs()));
      break;
    case TK_STAR:
      f1 = Pop();
      s = new State(OP_SPLIT, index++, f1->Start());
      f1->Patch(s);
      Push(new (arena) Fragment(s, s->out2p()));
      break;
    case TK_PLUS:
      f1 = Pop();
      s = new State(OP_SPLIT, index++, f1->Start());
      f1->Patch(s);
      Push(new (arena) Fragment(f1->Start(), s->out2p()));
      break;
    case TK_QUEST: {
      f1 = Pop();
      s = new State(OP_SPLIT, index++, f1->Start());
      ArrowList tmp(s->out2p());
      Push(new (arena) Fragment(s, f1->Outs().Append(tmp)));
      break;
    }
    case TK_OR:
      f2 = Pop();
      f1 = Pop();
      s = new State(OP_SPLIT, index++, f1->Start(), f2->Start());
      Push(new (arena) Fragment(s, f1->Outs().Append(f2->Outs())));
      break;
    case TK_EOF:
      f1 = Pop();
      f1->Patch(new State(OP_MATCH, index++));
      assert(stack.empty());
      return f1->Start();
    case TK_DOT:
    default:
      s = new State(opcode == TK_DOT ? OP_DOT : opcode, index++);
      Push(new (arena) Fragment(s, s->out1p()));
      break;
    case TK_ERROR:
    case TK_RPAREN:
    case TK_LPAREN:
      assert(0);
      break;
    }
  }

  assert(0);
  return nullptr;
}


Regex compile(const char* pattern) {
  TokenSequence raw(TokenSequence::RAW);

  PatternPreprocessor(pattern, raw).Process();
  if (!raw.Check()) return { nullptr, 0 };

  TokenSequence rpn(TokenSequence::RPN);
  RPNTransformer(raw, rpn, true).Transform();
  Compiler compiler;
  State* s = compiler.compile(rpn);

  return { s, compiler.NodeCount() };
}
