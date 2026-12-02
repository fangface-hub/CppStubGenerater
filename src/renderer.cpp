#include "renderer.h"

#include <jinja2cpp/template.h>
#include <jinja2cpp/template_env.h>

#include <fstream>
#include <iostream>

namespace fs = std::filesystem;

namespace stubgen {

jinja2::ValuesList ToList(const std::vector<std::string>& v) {
  jinja2::ValuesList l;
  for (const auto& s : v) l.emplace_back(s);
  return l;
}

namespace {

jinja2::ValuesList MethodsToList(const std::vector<MethodInfo>& ms) {
  jinja2::ValuesList methods;
  for (const auto& m : ms) {
    methods.emplace_back(jinja2::ValuesMap{{"id", m.id},
                                           {"name", m.name},
                                           {"ret", m.ret},
                                           {"params", m.params},
                                           {"args", m.args},
                                           {"quals", m.quals},
                                           {"slot_type", m.slotType},
                                           {"slot_index", m.slotIndex},
                                           {"is_void", m.isVoid}});
  }
  return methods;
}

}  // namespace

jinja2::ValuesMap BuildParams(const ClassInfo& ci, const RenderOptions& opt) {
  const std::string stubClass = ci.name + opt.suffix;
  jinja2::ValuesMap params;
  params["class_name"] = ci.name;
  params["qualified_class"] = "::" + ci.qualified;
  params["stub_class"] = stubClass;
  params["stub_header"] = stubClass + opt.headerExt;
  params["sut_header"] = opt.sutHeader.empty() ? ci.declFile : opt.sutHeader;
  // Header-only class: without an implementation file next to the header there is nothing
  // to include, so sut_source stays empty and the templates skip it.
  std::string sutSource = opt.sutSource;
  if (sutSource.empty()) {
    const fs::path impl = fs::path(ci.declFile).replace_extension(".cpp");
    std::error_code ec;
    if (fs::exists(fs::path(ci.declDir) / impl, ec)) sutSource = impl.string();
  }
  params["sut_source"] = sutSource;
  params["extra_includes"] = jinja2::ValuesList{};
  params["virtual_names"] = ToList(ci.virtualNames);
  params["slot_types"] = ToList(ci.slotTypes);
  params["skipped_methods"] = ToList(ci.skippedNames);
  params["methods"] = MethodsToList(ci.methods);
  return params;
}

jinja2::ValuesMap BuildFunctionParams(const FunctionInfo& fi, const RenderOptions& opt) {
  const std::string stubName = fi.name + opt.suffix;
  jinja2::ValuesMap params;
  params["function_name"] = fi.name;
  params["stub_name"] = stubName;
  params["stub_header"] = stubName + opt.headerExt;
  params["sut_header"] = opt.sutHeader.empty() ? fi.declFile : opt.sutHeader;
  params["namespaces"] = ToList(fi.namespaces);
  params["namespaces_rev"] =
      ToList(std::vector<std::string>(fi.namespaces.rbegin(), fi.namespaces.rend()));
  params["slot_types"] = ToList(fi.slotTypes);
  params["methods"] = MethodsToList(fi.methods);
  return params;
}

fs::path ResolveTemplateDir(const std::string& explicitDir, const fs::path& exePath,
                            const fs::path& fallback) {
  if (!explicitDir.empty()) return explicitDir;
  fs::path installed = exePath.parent_path().parent_path() / "share/cppstubgenerater/templates";
  std::error_code ec;
  return fs::is_directory(installed, ec) ? installed : fallback;
}

bool Render(const fs::path& tpl, const jinja2::ValuesMap& params, const fs::path& out) {
  jinja2::TemplateEnv env;
  env.GetSettings().trimBlocks = true;
  env.GetSettings().lstripBlocks = true;
  jinja2::Template t(&env);
  auto loaded = t.LoadFromFile(tpl.string());
  if (!loaded) {
    std::cerr << "template error (" << tpl << "): " << loaded.error().ToString() << "\n";
    return false;
  }
  auto rendered = t.RenderAsString(params);
  if (!rendered) {
    std::cerr << "render error (" << tpl << "): " << rendered.error().ToString() << "\n";
    return false;
  }
  std::ofstream os(out, std::ios::binary);
  if (!os) {
    std::cerr << "cannot write " << out << "\n";
    return false;
  }
  os << rendered.value();
  return true;
}

}  // namespace stubgen
