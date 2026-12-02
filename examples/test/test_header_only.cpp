#include <cassert>

#include "HeaderOnly.h"

int main() {
  HeaderOnly sut;
  sut.SetStubReturn(HeaderOnly::Method::Calc, 42);
  assert(sut.Calc(3) == 42);
  sut.SetUseReal(HeaderOnly::Method::Calc, true);
  assert(sut.Calc(3) == 7);  // real inline implementation
  sut.Reset();
  // Double is not stubbed (called from an inline body): it always runs the real code.
  assert(sut.Double(4) == 8);
  return 0;
}
