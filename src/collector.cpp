#include "collector.h"

#include <clang/AST/ASTContext.h>
#include <clang/AST/DeclCXX.h>
#include <clang/AST/RecursiveASTVisitor.h>
#include <clang/ASTMatchers/ASTMatchers.h>

#include <algorithm>
#include <filesystem>
#include <map>
#include <set>

using namespace clang;
using namespace clang::ast_matchers;
namespace fs = std::filesystem;

namespace stubgen {

namespace {

// Collects names of member functions of `cls` referenced from the visited code.
class MemberRefFinder : public RecursiveASTVisitor<MemberRefFinder> {
 public:
  explicit MemberRefFinder(const CXXRecordDecl* cls) : cls_(cls) {}
  std::set<std::string> names;

  bool VisitMemberExpr(MemberExpr* e) { return Note(e->getMemberDecl()); }
  bool VisitDeclRefExpr(DeclRefExpr* e) { return Note(e->getDecl()); }

 private:
  bool Note(const ValueDecl* d) {
    if (const auto* m = dyn_cast<CXXMethodDecl>(d))
      if (m->getParent() == cls_) names.insert(m->getNameAsString());
    return true;
  }
  const CXXRecordDecl* cls_;
};

// Members referenced by method bodies defined in the same file as the class (in-class or
// inline out-of-class). The virtual injection macro would also rewrite those references.
std::set<std::string> NamesUsedInHeaderBodies(const CXXRecordDecl* rec, const SourceManager& sm) {
  const FileID classFile = sm.getFileID(sm.getFileLoc(rec->getLocation()));
  MemberRefFinder finder(rec);
  for (const CXXMethodDecl* m : rec->methods()) {
    if (m->isImplicit()) continue;
    const FunctionDecl* def = nullptr;
    if (!m->hasBody(def) || !def) continue;
    if (sm.getFileID(sm.getFileLoc(def->getLocation())) != classFile) continue;
    finder.TraverseDecl(const_cast<FunctionDecl*>(def));
  }
  return finder.names;
}

// Fills return/parameter/qualifier text and the return-value slot of `mi` from `fn`.
void FillSignature(const FunctionDecl* fn, const PrintingPolicy& pp, MethodInfo& mi,
                   std::vector<std::string>& slotTypes) {
  QualType rt = fn->getReturnType();
  mi.ret = rt.getAsString(pp);
  mi.isVoid = rt->isVoidType();
  if (!mi.isVoid) {
    QualType slot = rt.getNonReferenceType().getUnqualifiedType();
    mi.slotType = slot.getAsString(pp);
    auto it = std::find(slotTypes.begin(), slotTypes.end(), mi.slotType);
    if (it == slotTypes.end()) it = slotTypes.insert(it, mi.slotType);
    mi.slotIndex = static_cast<int>(it - slotTypes.begin());
  }

  int i = 0;
  for (const ParmVarDecl* p : fn->parameters()) {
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
  if (const auto* cm = dyn_cast<CXXMethodDecl>(fn))
    if (cm->isConst()) mi.quals += " const";
  if (fn->getExceptionSpecType() == EST_BasicNoexcept) mi.quals += " noexcept";
}

}  // namespace

void Collector::run(const MatchFinder::MatchResult& r) {
  const auto* rec = r.Nodes.getNodeAs<CXXRecordDecl>("cls");
  if (!rec || info.found) return;
  rec = rec->getDefinition();
  if (!rec) return;
  const std::string qn = rec->getQualifiedNameAsString();
  if (qn != target_ && rec->getNameAsString() != target_) return;

  const SourceManager& sm = *r.SourceManager;
  if (sm.isInSystemHeader(rec->getLocation())) return;

  info.found = true;
  info.name = rec->getNameAsString();
  info.qualified = qn;
  const fs::path declPath(sm.getFilename(sm.getFileLoc(rec->getLocation())).str());
  info.declFile = declPath.filename().string();
  info.declDir = declPath.parent_path().string();

  PrintingPolicy pp(r.Context->getLangOpts());
  pp.SuppressScope = false;

  const std::set<std::string> inlineUsed = NamesUsedInHeaderBodies(rec, sm);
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
    if (!m->isVirtual() && inlineUsed.count(mi.name)) {
      if (std::find(info.skippedNames.begin(), info.skippedNames.end(), mi.name) ==
          info.skippedNames.end())
        info.skippedNames.push_back(mi.name);
      continue;
    }
    int n = idCount[mi.name]++;
    mi.id = n == 0 ? mi.name : mi.name + "_" + std::to_string(n);

    FillSignature(m, pp, mi, info.slotTypes);

    if (!m->isVirtual() && virt.insert(mi.name).second) info.virtualNames.push_back(mi.name);
    info.methods.push_back(std::move(mi));
  }
}

void FunctionCollector::run(const MatchFinder::MatchResult& r) {
  const auto* fn = r.Nodes.getNodeAs<FunctionDecl>("fn");
  if (!fn || fn->isTemplated() || fn->isTemplateInstantiation() ||
      fn->getDescribedFunctionTemplate() || fn->isDeleted() || fn->isVariadic() ||
      fn->isOverloadedOperator() || fn->isMain() || fn->getStorageClass() == SC_Static)
    return;
  const std::string qn = fn->getQualifiedNameAsString();
  if (qn != target_ && fn->getNameAsString() != target_) return;

  const SourceManager& sm = *r.SourceManager;
  if (sm.isInSystemHeader(fn->getLocation())) return;

  std::vector<std::string> ns;
  for (const DeclContext* dc = fn->getDeclContext(); dc && !dc->isTranslationUnit();
       dc = dc->getParent()) {
    if (const auto* n = dyn_cast<NamespaceDecl>(dc)) {
      if (n->isAnonymousNamespace()) return;
      ns.insert(ns.begin(), n->getNameAsString());
    } else if (!isa<LinkageSpecDecl>(dc)) {
      return;  // not a namespace-scope function
    }
  }
  if (info.found && (qn != info.qualified)) return;  // another function with the same short name

  PrintingPolicy pp(r.Context->getLangOpts());
  pp.SuppressScope = false;
  MethodInfo mi;
  mi.name = fn->getNameAsString();
  std::vector<std::string> slotTypes = info.slotTypes;
  FillSignature(fn, pp, mi, slotTypes);
  // Redeclarations are visited too; an overload is identified by its signature.
  for (const auto& m : info.methods)
    if (m.params == mi.params && m.quals == mi.quals) return;

  if (!info.found) {
    info.found = true;
    info.name = mi.name;
    info.qualified = qn;
    info.namespaces = std::move(ns);
    const fs::path declPath(sm.getFilename(sm.getFileLoc(fn->getLocation())).str());
    info.declFile = declPath.filename().string();
    info.declDir = declPath.parent_path().string();
  }
  info.slotTypes = std::move(slotTypes);
  const size_t n = info.methods.size();
  mi.id = n == 0 ? "Call" : "Call_" + std::to_string(n);
  info.methods.push_back(std::move(mi));
}

void AddFunctionMatcher(MatchFinder& finder, FunctionCollector& collector) {
  finder.addMatcher(functionDecl(unless(cxxMethodDecl())).bind("fn"), &collector);
}

FunctionInfo CollectFunctionFromCode(const std::string& code, const std::string& functionName,
                                     const std::vector<std::string>& args) {
  FunctionCollector collector(functionName);
  MatchFinder finder;
  AddFunctionMatcher(finder, collector);
  std::unique_ptr<tooling::FrontendActionFactory> factory =
      tooling::newFrontendActionFactory(&finder);
  std::unique_ptr<FrontendAction> action = factory->create();
  tooling::runToolOnCodeWithArgs(std::move(action), code, args, "input.cpp");
  return collector.info;
}

void AddClassMatcher(MatchFinder& finder, Collector& collector) {
  finder.addMatcher(cxxRecordDecl(isClass(), isDefinition()).bind("cls"), &collector);
}

ClassInfo CollectFromCode(const std::string& code, const std::string& className,
                          const std::vector<std::string>& args) {
  Collector collector(className);
  MatchFinder finder;
  AddClassMatcher(finder, collector);
  std::unique_ptr<tooling::FrontendActionFactory> factory =
      tooling::newFrontendActionFactory(&finder);
  std::unique_ptr<FrontendAction> action = factory->create();
  tooling::runToolOnCodeWithArgs(std::move(action), code, args, "input.cpp");
  return collector.info;
}

}  // namespace stubgen
