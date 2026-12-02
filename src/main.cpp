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
    llvm::cl::init(""), llvm::cl::cat(Category));
static llvm::cl::opt<std::string> FunctionOpt(
    "function",
    llvm::cl::desc("Free function to stub, all overloads (qualified or unqualified name)"),
    llvm::cl::init(""), llvm::cl::cat(Category));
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
  if (ClassOpt.empty() == FunctionOpt.empty()) {
    std::cerr << "specify exactly one of --class and --function\n";
    return 2;
  }
  tooling::ClangTool tool(parser->getCompilations(), parser->getSourcePathList());

  // Headers would otherwise be parsed as C; the SUT is C++.
  tool.appendArgumentsAdjuster(tooling::getInsertArgumentAdjuster(
      {"-x", "c++"}, tooling::ArgumentInsertPosition::BEGIN));

  const bool isFunction = !FunctionOpt.empty();
  stubgen::Collector collector(ClassOpt);
  stubgen::FunctionCollector fnCollector(FunctionOpt);
  ast_matchers::MatchFinder finder;
  if (isFunction)
    stubgen::AddFunctionMatcher(finder, fnCollector);
  else
    stubgen::AddClassMatcher(finder, collector);
  // Keep going on diagnostics unrelated to the target.
  int rc = tool.run(tooling::newFrontendActionFactory(&finder).get());
  const bool found = isFunction ? fnCollector.info.found : collector.info.found;
  if (!found) {
    std::cerr << (isFunction ? "function '" : "class '")
              << (isFunction ? FunctionOpt : ClassOpt).getValue() << "' not found"
              << (rc ? " (parse errors occurred)" : "") << "\n";
    return 1;
  }
  if (rc) std::cerr << "warning: parse errors occurred; output may be incomplete\n";

  stubgen::RenderOptions ro;
  ro.suffix = SuffixOpt;
  ro.headerExt = HeaderExtOpt;
  ro.sutHeader = SutHeaderOpt;
  ro.sutSource = SutSourceOpt;
  const jinja2::ValuesMap params = isFunction ? stubgen::BuildFunctionParams(fnCollector.info, ro)
                                              : stubgen::BuildParams(collector.info, ro);
  const std::string name = isFunction ? fnCollector.info.name : collector.info.name;
  const std::string base = name + SuffixOpt;

  fs::path outDir = OutDirOpt.getValue();
  std::error_code ec;
  fs::create_directories(outDir, ec);
  fs::path exe = llvm::sys::fs::getMainExecutable(argv[0], (void*)&main);
  fs::path tdir = stubgen::ResolveTemplateDir(TemplateDirOpt, exe, STUBGEN_DEFAULT_TEMPLATE_DIR);
  // Function mode has its own default templates unless the user names one explicitly.
  const std::string headerTpl = isFunction && !HeaderTplOpt.getNumOccurrences()
                                    ? "stub_function.h.j2" : HeaderTplOpt.getValue();
  const std::string sourceTpl = isFunction && !SourceTplOpt.getNumOccurrences()
                                    ? "stub_function.cpp.j2" : SourceTplOpt.getValue();
  bool ok = stubgen::Render(tdir / headerTpl, params, outDir / (base + HeaderExtOpt));
  ok = stubgen::Render(tdir / sourceTpl, params, outDir / (base + SourceExtOpt)) && ok;
  if (!isFunction)
    ok = stubgen::Render(tdir / RealTplOpt.getValue(), params,
                         outDir / (name + "Real" + SourceExtOpt)) && ok;
  return ok ? 0 : 1;
}
