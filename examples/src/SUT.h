#pragma once
#include <string>

class SUT {
 public:
  int Calc(int x);
  int Process(int x);
  std::string Name() const;
  void Reset();

 protected:
  int Double(int v);

 private:
  int Increment(int v);
};
