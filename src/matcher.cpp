
#include <regex.hpp>
#include <iostream>
#include <algorithm>
#include <compare>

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

