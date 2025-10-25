
#include <regex.hpp>
#include <unistd.h>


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
  RPNTransformer(raw, rpn).Transform();
  Compiler compiler;
  State* s = compiler.compile(rpn);

  return { s, compiler.NodeCount() };
}
