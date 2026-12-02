// cppstubgen: generates a test stub (header + source) for a C++ class.
// Code is analysed with Clang LibTooling (compiler options follow "--"),
// output is rendered from Jinja2 templates with Jinja2Cpp.
#include <clang/ASTMatchers/ASTMatchFinder.h>
#include <clang/Tooling/CommonOptionsParser.h>
#include <clang/Tooling/Tooling.h>
#include <llvm/Support/CommandLine.h>
#include <llvm/Support/FileSystem.h>

#include <filesystem>
#include <iostream>
#include <string>

#include "collector.h"
#include "renderer.h"

#ifndef STUBGEN_VERSION
#define STUBGEN_VERSION "unknown"
#endif
#ifndef STUBGEN_DEFAULT_TEMPLATE_DIR
#define STUBGEN_DEFAULT_TEMPLATE_DIR "templates"
#endif

using namespace clang;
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

  stubgen::Collector collector(ClassOpt);
  ast_matchers::MatchFinder finder;
  stubgen::AddClassMatcher(finder, collector);
  // Keep going on diagnostics unrelated to the class.
  int rc = tool.run(tooling::newFrontendActionFactory(&finder).get());
  const stubgen::ClassInfo& ci = collector.info;
  if (!ci.found) {
    std::cerr << "class '" << ClassOpt.getValue() << "' not found"
              << (rc ? " (parse errors occurred)" : "") << "\n";
    return 1;
  }
  if (rc) std::cerr << "warning: parse errors occurred; output may be incomplete\n";

  stubgen::RenderOptions ro;
  ro.suffix = SuffixOpt;
  ro.headerExt = HeaderExtOpt;
  ro.sutHeader = SutHeaderOpt;
  ro.sutSource = SutSourceOpt;
  const jinja2::ValuesMap params = stubgen::BuildParams(ci, ro);
  const std::string base = ci.name + SuffixOpt;

  fs::path outDir = OutDirOpt.getValue();
  std::error_code ec;
  fs::create_directories(outDir, ec);
  fs::path exe = llvm::sys::fs::getMainExecutable(argv[0], (void*)&main);
  fs::path tdir = stubgen::ResolveTemplateDir(TemplateDirOpt, exe, STUBGEN_DEFAULT_TEMPLATE_DIR);
  bool ok = stubgen::Render(tdir / HeaderTplOpt.getValue(), params, outDir / (base + HeaderExtOpt));
  ok = stubgen::Render(tdir / SourceTplOpt.getValue(), params, outDir / (base + SourceExtOpt)) && ok;
  ok = stubgen::Render(tdir / RealTplOpt.getValue(), params,
                       outDir / (ci.name + "Real" + SourceExtOpt)) && ok;
  return ok ? 0 : 1;
}
