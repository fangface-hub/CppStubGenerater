#pragma once

// Class without a separate implementation file (all methods defined inline).
class HeaderOnly {
 public:
  int Calc(int x) { return Double(x) + 1; }  // calls Double, so Double is not stubbed
  int Double(int v) { return v * 2; }
  void Reset() { count_ = 0; }

 private:
  int count_ = 0;
};
