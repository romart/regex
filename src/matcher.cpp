
#include <regex.hpp>
#include <iostream>
#include <algorithm>
#include <compare>
#include <thread>

void Matcher::AddNextState(State* s) {
  AddState(next, s);
}

void Matcher::SetStartState() {
  l1.clear(); l2.clear();
  current = &l1;
  next = &l2;
  ++curIdx;

  AddState(current, regex.Start());
}

void Matcher::Swap() {
  std::swap(current, next);
  next->clear();
}

void Matcher::AddState(StateList* l, State* s) {
  if (s == nullptr || CheckStep(s)) {
    return;
  }

  MarkStep(s);

  if (s->Op() == OP_SPLIT) {
    AddState(l, s->out1());
    AddState(l, s->out2());
    return;
  }

  l->push_back(s);
}

void State::Dump(std::ostream& os) const {
  os << "State #" << Idx() << " (" << static_cast<const void*>(this) << ")";
  if (Op() == OP_MATCH) {
    os << " { MATCH }";
  } else if (Op() == OP_SPLIT) {
    assert(out1() != nullptr);
    assert(out2() != nullptr);
    os << " { SPLIT -> [ #" << out1()->Idx() << ", #" << out2()->Idx() << " ] }";
  } else {
    assert(out1() != nullptr);
    assert(out2() == nullptr);
    os << " { ";
    if (Op() == OP_DOT) {
      os << "<.>";
    } else {
      os << "$" << static_cast<char>(Op());
    }
    os << " -> [ #" << out1()->Idx() << " ] }";
  }
}

void Matcher::Step(char c) {
  ++curIdx;

  for (auto s : *current) {
    if (s->Match(c)) {
      AddNextState(s->out1());
    }
  }
}

bool Matcher::IsMatched() {
  for (auto s : *current) {
    if (s->Op() == OP_MATCH) {
      return true;
    }
  }
  return false;
}

bool Matcher::Match(const std::string& str) {

  SetStartState();

  for (auto c : str) {
    Step(c);
    Swap();
  }

  return IsMatched();
}

int DFAMatcher::CompareLists(const StateList& l, const StateList& r) {
  auto itl = l.cbegin();
  auto itr = r.cbegin();
  auto iel = l.cend();
  auto ier = r.cend();

  while (itl != iel && itr != ier) {
    int diff = *itl - *itr;
    if (diff == 0) {
      ++itl; ++itr;
    } else {
      return diff;
    }
  }

  if (itl < iel) return +1;
  if (itr < ier) return -1;
  return 0;
}


DFAMatcher::DFAState* DFAMatcher::DState(StateList& l) {
  std::sort(l.begin(), l.end());

  DFAState **dp, *d;
  dp = &dstart;


  while ((d = *dp) != nullptr) {
    int cmp = CompareLists(l, d->list);
    if (cmp < 0) {
      dp = &d->left;
    } else if (cmp > 0) {
      dp = &d->right;
    } else {
      return d;
    }
  }

  d = new DFAState();
  d->list.insert(d->list.end(), l.begin(), l.end());

  return *dp = d;
}

DFAMatcher::DFAState* DFAMatcher::NextState(DFAState* d, char c) {
  current = &d->list;
  next->clear();

  Step(c);

  return d->next[c] = DState(*next);
}

DFAMatcher::DFAState* DFAMatcher::StartState() {

  DFAState *s = dstart;

  if (s == nullptr) {
    SetStartState();
    s = DState(*current);
  }

  return s;
}


bool DFAMatcher::Match(const std::string& str) {
  DFAState* d = StartState();
  DFAState* n = nullptr;

  for (auto c : str) {
    n = d->next[c];
    if (n == nullptr) {
      n = NextState(d, c);
    }
    d = n;
  }

  current = &d->list;
  return IsMatched();
}

// --------------- VM Matcher --------------------------
//

void VmMatcher::InitMatch() {
  list1.clear();
  list2.clear();
  captures.clear();

  clist = &list1;
  nlist = &list2;

  clist->push_back({Captures(regex.GroupCount())});
}

bool VmMatcher::Match(const char* str) {
  bool matched = false;

  InitMatch();
  // std::cout << "Match string '" << str << "' ..." << std::endl;

  bool done = false;
  uint32_t i = 0;

  while (!done) {
  // for (uint32_t i = 0; str[i] != '\0'; ++i) {
    char c = str[i];
    // std::cout << "Check symbol #" << i << " '" << c << "'" << std::endl;
    // std::cout << "CLIST SIZE: " << clist->size() << std::endl;

    // for (auto& t : *clist) {
    for (uint32_t id = 0; id < clist->size(); ++id) {
      Thread& t = (*clist)[id];
      const Insn& insn = regex[t.pc];
      // std::cout << "CLIST[" << id << " / " << clist->size() << "]" << std::endl;
      // std::cout << "PC = $" << t.pc << " (" << static_cast<int>(insn.opcode) << "): ";
      switch (insn.opcode) {
        case VmOpcode::BC_MATCH:
          // captures = std::move(t.captures);
          captures = t.captures;
          if (c == '\0') {
            // std::cout << "=====MATCH!=====" << std::endl;
            matched = true;
            goto done_step;
          } else {
            // std::cout << "^^^^PARTIAL MATCH (UNMATCH, SKIP) ^^^^" << std::endl;
          }
        case VmOpcode::BC_CAPTURE:
          // std::cout << "CAPTURE GROUP #" << insn.id << std::endl;
          // std::cout << "CAPTURES SIZE = " << t.captures.size() << std::endl;
          t.captures[insn.id].end = i;
          clist->push_back({t.captures, t.pc + 1});
          break;
        case VmOpcode::BC_SAVE:
          // std::cout << "START GROUP #" << insn.id << std::endl;
          // std::cout << "CAPTURES SIZE = " << t.captures.size() << std::endl;
          t.captures[insn.id].begin = i;
          clist->push_back({t.captures, t.pc + 1});
          break;
        case VmOpcode::BC_SPLIT: {
          // std::cout << "SPLIT CFG -> [ $" << insn.next[0] << ", $" << insn.next[1] << " ]" <<  std::endl;
          // std::cout << "CAPTURES SIZE (0) = " << t.captures.size() << std::endl;
          auto tmp = t.captures;

          clist->push_back({tmp, insn.next[0]});
          // std::cout << "CAPTURES SIZE (1) = " << t.captures.size() << std::endl;
          clist->push_back({tmp, insn.next[1]});
          break;
        }
        case VmOpcode::BC_JMP:
          // std::cout << "JMP CFG -> $" << insn.next[0] << std::endl;
          // std::cout << "CAPTURES SIZE = " << t.captures.size() << std::endl;
          clist->push_back({t.captures, insn.next[0]});
          break;
        case VmOpcode::BC_CHAR:
          // std::cout << "CHECK C '" << static_cast<char>(insn.c) << "' ... ";
          if (insn.c != c) {
            // std::cout << "NOT MATCH, THREAD DIES" << std::endl;
            // break;
          } else {
            // std::cout << "MATCH, MOVE NEXT PC" << std::endl;
            // std::cout << "ADD NLIST: #" << nlist->size() << ", CAPTURES SIZE = " << t.captures.size() << std::endl;
            nlist->push_back({t.captures, t.pc + 1});
          }
          break;
        case VmOpcode::BC_DOT:
          // std::cout << "DOT ";
          if (c != '\0') {
            // std::cout << "MATHCH" << std::endl;
            // std::cout << "ADD NLIST: #" << nlist->size() << ", CAPTURES SIZE = " << t.captures.size() << std::endl;
            nlist->push_back({t.captures, t.pc + 1});
          } else {
            // std::cout << "SKIP DOT ON END OF STRING" << std::endl;
          }
          break;
      }
    }
  done_step:
    // std::cout << "nlist size: " << nlist->size() << std::endl;
    std::swap(nlist, clist);
    nlist->clear();
    if (c != '\0') ++i;
    else done = clist->empty();
  }

  return matched;
}


