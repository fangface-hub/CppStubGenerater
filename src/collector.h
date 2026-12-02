// Extracts ClassInfo from C++ sources with Clang LibTooling.
#pragma once
#include <clang/ASTMatchers/ASTMatchFinder.h>
#include <clang/Tooling/Tooling.h>

#include <memory>
#include <string>
#include <vector>

#include "class_info.h"

namespace stubgen {

class Collector : public clang::ast_matchers::MatchFinder::MatchCallback {
 public:
  explicit Collector(std::string targetClass) : target_(std::move(targetClass)) {}
  void run(const clang::ast_matchers::MatchFinder::MatchResult& r) override;

  ClassInfo info;

 private:
  std::string target_;
};

// Registers the matcher that feeds `collector`.
void AddClassMatcher(clang::ast_matchers::MatchFinder& finder, Collector& collector);

// Parses in-memory `code` (as C++) and collects `className`. Used by tests.
ClassInfo CollectFromCode(const std::string& code, const std::string& className,
                          const std::vector<std::string>& args = {"-std=c++17"});

}  // namespace stubgen
