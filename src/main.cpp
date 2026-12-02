// cppstubgen: generates a test stub (header + source) for a C++ class.
// Code is analysed with Clang LibTooling (compiler options follow "--"),
// output is rendered from Jinja2 templates with Jinja2Cpp.
#include <clang/AST/ASTContext.h>
#include <clang/AST/DeclCXX.h>
#include <clang/ASTMatchers/ASTMatchFinder.h>
#include <clang/ASTMatchers/ASTMatchers.h>
#include <clang/Frontend/FrontendActions.h>
#include <clang/Tooling/CommonOptionsParser.h>
#include <clang/Tooling/Tooling.h>
#include <llvm/Support/CommandLine.h>
#include <llvm/Support/FileSystem.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <jinja2cpp/template.h>
#include <jinja2cpp/template_env.h>
#include <jinja2cpp/user_callable.h>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#ifndef STUBGEN_VERSION
#define STUBGEN_VERSION "unknown"
#endif
#ifndef STUBGEN_DEFAULT_TEMPLATE_DIR
#define STUBGEN_DEFAULT_TEMPLATE_DIR "templates"
#endif

using namespace clang;
using namespace clang::ast_matchers;
namespace fs = std::filesystem;

static llvm::cl::OptionCategory Category("cppstubgen options");
static llvm::cl::opt<std::string> ClassOpt(
    "class", llvm::cl::desc("Class to stub (qualified or unqualified name)"),
    llvm::cl::Required, llvm::cl::cat(Category));
static llvm::cl::opt<std::string> OutDirOpt(
    "output-dir", llvm::cl::desc("Output directory"), llvm::cl::init("."),
    llvm::cl::cat(Category));
static llvm::cl::opt<std::string> TemplateDirOpt(
    "template-dir", llvm::cl::desc("Directory containing the Jinja2 templates"),
    llvm::cl::init(""), llvm::cl::cat(Category));
static llvm::cl::opt<std::string> SuffixOpt(
    "suffix", llvm::cl::desc("Stub class name suffix"), llvm::cl::init("Stub"),
    llvm::cl::cat(Category));
static llvm::cl::opt<std::string> HeaderTplOpt(
    "header-template", llvm::cl::desc("Header template file name"),
    llvm::cl::init("stub_header.h.j2"), llvm::cl::cat(Category));
static llvm::cl::opt<std::string> SourceTplOpt(
    "source-template", llvm::cl::desc("Source template file name"),
    llvm::cl::init("stub_source.cpp.j2"), llvm::cl::cat(Category));
static llvm::cl::opt<std::string> RealTplOpt(
    "real-template", llvm::cl::desc("Real-SUT wrapper template file name"),
    llvm::cl::init("stub_real.cpp.j2"), llvm::cl::cat(Category));
static llvm::cl::opt<std::string> SutSourceOpt(
    "sut-source",
    llvm::cl::desc("Name used to #include the SUT implementation (default: SUT header with .cpp)"),
    llvm::cl::init(""), llvm::cl::cat(Category));
static llvm::cl::opt<std::string> HeaderExtOpt(
    "header-ext", llvm::cl::desc("Extension of the generated header"),
    llvm::cl::init(".h"), llvm::cl::cat(Category));
static llvm::cl::opt<std::string> SourceExtOpt(
    "source-ext", llvm::cl::desc("Extension of the generated source"),
    llvm::cl::init(".cpp"), llvm::cl::cat(Category));
static llvm::cl::opt<std::string> SutHeaderOpt(
    "sut-header",
    llvm::cl::desc("Header name used in #include (default: file declaring the class)"),
    llvm::cl::init(""), llvm::cl::cat(Category));

namespace {

struct MethodInfo {
  std::string id, name, ret, params, args, quals, slotType;
  int slotIndex = -1;
  bool isVoid = false;
};

struct ClassInfo {
  bool found = false;
  std::string name, qualified, declFile;
  std::vector<MethodInfo> methods;
  std::vector<std::string> virtualNames;
  std::vector<std::string> slotTypes;
};

class Collector : public MatchFinder::MatchCallback {
 public:
  ClassInfo info;

  void run(const MatchFinder::MatchResult& r) override {
    const auto* rec = r.Nodes.getNodeAs<CXXRecordDecl>("cls");
    if (!rec || info.found) return;
    rec = rec->getDefinition();
    if (!rec) return;
    const std::string qn = rec->getQualifiedNameAsString();
    if (qn != ClassOpt && rec->getNameAsString() != ClassOpt) return;

    const SourceManager& sm = *r.SourceManager;
    // Skip system headers and the generated stub itself.
    if (sm.isInSystemHeader(rec->getLocation())) return;

    info.found = true;
    info.name = rec->getNameAsString();
    info.qualified = qn;
    info.declFile = fs::path(sm.getFilename(sm.getFileLoc(rec->getLocation())).str())
                        .filename()
                        .string();

    PrintingPolicy pp(r.Context->getLangOpts());
    pp.SuppressScope = false;

    std::map<std::string, int> idCount;
    std::set<std::string> virt;
    for (const CXXMethodDecl* m : rec->methods()) {
      if (m->isImplicit() || m->isStatic() || m->isDeleted()) continue;
      if (isa<CXXConstructorDecl>(m) || isa<CXXDestructorDecl>(m)) continue;
      if (m->isOverloadedOperator() || isa<CXXConversionDecl>(m)) continue;
      if (m->isPureVirtual() || m->hasAttr<FinalAttr>()) continue;
      if (m->isTemplateInstantiation() || m->getDescribedFunctionTemplate()) continue;

      MethodInfo mi;
      mi.name = m->getNameAsString();
      int n = idCount[mi.name]++;
      mi.id = n == 0 ? mi.name : mi.name + "_" + std::to_string(n);

      QualType rt = m->getReturnType();
      mi.ret = rt.getAsString(pp);
      mi.isVoid = rt->isVoidType();
      if (!mi.isVoid) {
        QualType slot = rt.getNonReferenceType().getUnqualifiedType();
        mi.slotType = slot.getAsString(pp);
        auto it = std::find(info.slotTypes.begin(), info.slotTypes.end(), mi.slotType);
        if (it == info.slotTypes.end()) it = info.slotTypes.insert(it, mi.slotType);
        mi.slotIndex = static_cast<int>(it - info.slotTypes.begin());
      }

      int i = 0;
      for (const ParmVarDecl* p : m->parameters()) {
        std::string pname = p->getNameAsString();
        if (pname.empty()) pname = "arg" + std::to_string(i);
        if (i) {
          mi.params += ", ";
          mi.args += ", ";
        }
        mi.params += p->getType().getAsString(pp) + " " + pname;
        const bool rvalue = p->getType()->isRValueReferenceType();
        mi.args += rvalue ? "std::move(" + pname + ")" : pname;
        ++i;
      }
      if (m->isConst()) mi.quals += " const";
      if (m->getExceptionSpecType() == EST_BasicNoexcept) mi.quals += " noexcept";

      if (!m->isVirtual() && virt.insert(mi.name).second) info.virtualNames.push_back(mi.name);
      else if (m->isVirtual()) { /* already virtual: nothing to inject */ }
      info.methods.push_back(std::move(mi));
    }
  }
};

jinja2::ValuesList ToList(const std::vector<std::string>& v) {
  jinja2::ValuesList l;
  for (const auto& s : v) l.emplace_back(s);
  return l;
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

// --template-dir, else <prefix>/share/cppstubgenerater/templates next to the
// installed binary, else the source tree the binary was built from.
fs::path ResolveTemplateDir(const char* argv0) {
  if (!TemplateDirOpt.empty()) return TemplateDirOpt.getValue();
  std::string exe = llvm::sys::fs::getMainExecutable(argv0, (void*)&ResolveTemplateDir);
  fs::path installed =
      fs::path(exe).parent_path().parent_path() / "share/cppstubgenerater/templates";
  std::error_code ec;
  return fs::is_directory(installed, ec) ? installed : fs::path(STUBGEN_DEFAULT_TEMPLATE_DIR);
}

}  // namespace

int main(int argc, const char** argv) {
  llvm::cl::SetVersionPrinter(
      [](llvm::raw_ostream& os) { os << "cppstubgen " << STUBGEN_VERSION << "\n"; });
  auto parser = tooling::CommonOptionsParser::create(argc, argv, Category);
  if (!parser) {
    llvm::errs() << parser.takeError();
    return 2;
  }
  tooling::ClangTool tool(parser->getCompilations(), parser->getSourcePathList());

  // Headers would otherwise be parsed as C; the SUT is C++.
  tool.appendArgumentsAdjuster(tooling::getInsertArgumentAdjuster(
      {"-x", "c++"}, tooling::ArgumentInsertPosition::BEGIN));

  Collector collector;
  MatchFinder finder;
  finder.addMatcher(cxxRecordDecl(isClass(), isDefinition()).bind("cls"), &collector);
  // Keep going on diagnostics unrelated to the class.
  int rc = tool.run(tooling::newFrontendActionFactory(&finder).get());
  const ClassInfo& ci = collector.info;
  if (!ci.found) {
    std::cerr << "class '" << ClassOpt.getValue() << "' not found"
              << (rc ? " (parse errors occurred)" : "") << "\n";
    return 1;
  }
  if (rc) std::cerr << "warning: parse errors occurred; output may be incomplete\n";

  const std::string stubClass = ci.name + SuffixOpt;
  const std::string base = stubClass;
  const std::string stubHeader = base + HeaderExtOpt;

  jinja2::ValuesMap params;
  params["class_name"] = ci.name;
  params["qualified_class"] = "::" + ci.qualified;
  params["stub_class"] = stubClass;
  params["stub_header"] = stubHeader;
  params["sut_header"] = SutHeaderOpt.empty() ? ci.declFile : SutHeaderOpt.getValue();
  params["sut_source"] =
      SutSourceOpt.empty()
          ? fs::path(ci.declFile).replace_extension(".cpp").string()
          : SutSourceOpt.getValue();
  params["extra_includes"] = jinja2::ValuesList{};
  params["virtual_names"] = ToList(ci.virtualNames);
  params["slot_types"] = ToList(ci.slotTypes);
  jinja2::ValuesList methods;
  for (const auto& m : ci.methods) {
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
  params["methods"] = std::move(methods);

  fs::path outDir = OutDirOpt.getValue();
  std::error_code ec;
  fs::create_directories(outDir, ec);
  fs::path tdir = ResolveTemplateDir(argv[0]);
  bool ok = Render(tdir / HeaderTplOpt.getValue(), params, outDir / stubHeader);
  ok = Render(tdir / SourceTplOpt.getValue(), params, outDir / (base + SourceExtOpt)) && ok;
  ok = Render(tdir / RealTplOpt.getValue(), params,
              outDir / (ci.name + "Real" + SourceExtOpt)) && ok;
  return ok ? 0 : 1;
}
