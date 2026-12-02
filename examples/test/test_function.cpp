#include <cassert>

#include "Util.h"

int main() {
  // Twice() is compiled with --include ReadStub.h, so its util::Read() calls reach the stub.
  util::ReadStubControl::SetStubReturn(util::ReadStubControl::Method::Call, 5);
  assert(Twice(1) == 10);
  util::ReadStubControl::SetStubReturn(util::ReadStubControl::Method::Call_1, 7);
  assert(util::Read("x") == 7);
  util::ReadStubControl::Reset();
  return 0;
}
