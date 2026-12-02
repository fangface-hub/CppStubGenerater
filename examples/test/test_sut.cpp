#include <cassert>
#include <iostream>

int main() {
  SUT s;
  s.SetStubReturn(SUT::Method::Calc, 10);
  s.SetUseReal(SUT::Method::Process, true);
  assert(s.Process(1) == 11);  // real Process calls stubbed Calc
  s.SetStubReturn(SUT::Method::Name, std::string("stub"));
  assert(s.Name() == "stub");
  s.SetUseReal(SUT::Method::Name, true);
  assert(s.Name() == "real");
  s.Reset();
  std::cout << "OK\n";
}
