#include "SUT.h"

#include <stdexcept>

int SUT::Calc(int x) {
  if (x < 0) throw std::invalid_argument("negative");
  return Double(x);
}
int SUT::Process(int x) {
  try {
    return Increment(Calc(x));
  } catch (const std::invalid_argument&) {
    return -1;
  }
}
std::string SUT::Name() const { return "real"; }
void SUT::Reset() {}
int SUT::Double(int v) { return v * 2; }
int SUT::Increment(int v) { return v + 1; }
