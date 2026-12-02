#pragma once

namespace util {
// Free functions (overloaded). The implementation is not linked in the test: it is stubbed.
int Read(int id);
int Read(const char* name);
}  // namespace util

int Twice(int id);  // uses util::Read
