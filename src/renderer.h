// Template rendering of the generated stub files.
#pragma once
#include <jinja2cpp/value.h>

#include <filesystem>
#include <string>
#include <vector>

#include "class_info.h"

namespace stubgen {

struct RenderOptions {
  std::string suffix = "Stub";
  std::string headerExt = ".h";
  std::string sutHeader;  // empty: file declaring the class
  std::string sutSource;  // empty: sutHeader with ".cpp"
};

jinja2::ValuesList ToList(const std::vector<std::string>& v);

// Template parameters for `ci`.
jinja2::ValuesMap BuildParams(const ClassInfo& ci, const RenderOptions& opt);

// Template parameters for the free function `fi`.
jinja2::ValuesMap BuildFunctionParams(const FunctionInfo& fi, const RenderOptions& opt);

// --template-dir if given, else <prefix>/share/cppstubgenerater/templates next to the
// installed binary `exePath`, else `fallback` (the source tree).
std::filesystem::path ResolveTemplateDir(const std::string& explicitDir,
                                         const std::filesystem::path& exePath,
                                         const std::filesystem::path& fallback);

// Renders `tpl` with `params` into `out`; reports errors on stderr.
bool Render(const std::filesystem::path& tpl, const jinja2::ValuesMap& params,
            const std::filesystem::path& out);

}  // namespace stubgen
