// Data model describing the class to be stubbed.
#pragma once
#include <string>
#include <vector>

namespace stubgen {

struct MethodInfo {
  std::string id, name, ret, params, args, quals, slotType;
  int slotIndex = -1;
  bool isVoid = false;
};

struct ClassInfo {
  bool found = false;
  std::string name, qualified, declFile, declDir;
  std::vector<MethodInfo> methods;
  std::vector<std::string> virtualNames;
  std::vector<std::string> slotTypes;
  // Methods called from bodies defined in the header; they cannot be made virtual, so they
  // are not stubbed.
  std::vector<std::string> skippedNames;
};

// Data model describing the free function (all its overloads) to be stubbed.
struct FunctionInfo {
  bool found = false;
  std::string name, qualified, declFile, declDir;
  std::vector<std::string> namespaces;  // outermost first
  std::vector<MethodInfo> methods;      // one entry per overload
  std::vector<std::string> slotTypes;
};

}  // namespace stubgen
