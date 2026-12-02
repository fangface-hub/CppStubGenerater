#include <cassert>
#include <iostream>

int main() {
  SUT s;
  s.SetStubReturn(SUT::Method::Calc, 10);
  s.SetUseReal(SUT::Method::Process, true);
  s.SetUseReal(SUT::Method::Increment, true);
  assert(s.Process(1) == 11);  // real Process calls stubbed Calc
  s.SetStubReturn(SUT::Method::Name, std::string("stub"));
  assert(s.Name() == "stub");
  s.SetUseReal(SUT::Method::Name, true);
  assert(s.Name() == "real");
  s.SetStubReturn(SUT::Method::Double, 100);   // protected
  s.SetUseReal(SUT::Method::Increment, false);
  s.SetStubReturn(SUT::Method::Increment, 7);  // private
  s.SetUseReal(SUT::Method::Calc, true);
  s.SetUseReal(SUT::Method::Process, true);
  assert(s.Calc(1) == 100);
  assert(s.Process(1) == 7);
  s.Reset();
  std::cout << "OK\n";
}
