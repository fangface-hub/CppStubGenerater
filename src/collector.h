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

// Collects every overload of a namespace-scope function (qualified or unqualified name).
class FunctionCollector : public clang::ast_matchers::MatchFinder::MatchCallback {
 public:
  explicit FunctionCollector(std::string target) : target_(std::move(target)) {}
  void run(const clang::ast_matchers::MatchFinder::MatchResult& r) override;

  FunctionInfo info;

 private:
  std::string target_;
};

void AddFunctionMatcher(clang::ast_matchers::MatchFinder& finder, FunctionCollector& collector);

// Parses in-memory `code` (as C++) and collects `functionName`. Used by tests.
FunctionInfo CollectFunctionFromCode(const std::string& code, const std::string& functionName,
                                     const std::vector<std::string>& args = {"-std=c++17"});

// Parses in-memory `code` (as C++) and collects `className`. Used by tests.
ClassInfo CollectFromCode(const std::string& code, const std::string& className,
                          const std::vector<std::string>& args = {"-std=c++17"});

}  // namespace stubgen
