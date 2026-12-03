// Unit tests for the collector and renderer.
#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>

#include "collector.h"
#include "renderer.h"

namespace fs = std::filesystem;
using namespace stubgen;

namespace {

std::string ReadFile(const fs::path& p) {
  std::ifstream is(p, std::ios::binary);
  std::stringstream ss;
  ss << is.rdbuf();
  return ss.str();
}

const MethodInfo* Find(const ClassInfo& ci, const std::string& id) {
  for (const auto& m : ci.methods)
    if (m.id == id) return &m;
  return nullptr;
}

// ---- Collector ----------------------------------------------------------

}  // namespace

TEST(Collector, SimpleClass) {
  ClassInfo ci = CollectFromCode(R"(
    class Foo {
     public:
      int Calc(int x);
      void Reset();
    };)", "Foo");
  EXPECT_TRUE(ci.found);
  EXPECT_EQ(ci.name, std::string("Foo"));
  EXPECT_EQ(ci.qualified, std::string("Foo"));
  EXPECT_EQ(ci.declFile, std::string("input.cpp"));
  EXPECT_EQ(ci.methods.size(), size_t(2));
  const MethodInfo* calc = Find(ci, "Calc");
  EXPECT_TRUE(calc != nullptr);
  if (calc) {
    EXPECT_EQ(calc->ret, std::string("int"));
    EXPECT_EQ(calc->params, std::string("int x"));
    EXPECT_EQ(calc->args, std::string("x"));
    EXPECT_TRUE(!calc->isVoid);
    EXPECT_EQ(calc->slotType, std::string("int"));
    EXPECT_EQ(calc->slotIndex, 0);
  }
  const MethodInfo* reset = Find(ci, "Reset");
  EXPECT_TRUE(reset != nullptr);
  if (reset) {
    EXPECT_TRUE(reset->isVoid);
    EXPECT_EQ(reset->slotIndex, -1);
    EXPECT_TRUE(reset->params.empty());
  }
}

TEST(Collector, NotFound) {
  EXPECT_TRUE(!CollectFromCode("class Foo {};", "Bar").found);
  // Only `class` declarations are matched, not `struct`.
  EXPECT_TRUE(!CollectFromCode("struct S { int F(); };", "S").found);
  // Declaration without definition.
  EXPECT_TRUE(!CollectFromCode("class Fwd; Fwd* p;", "Fwd").found);
  // Invalid code yields nothing for an unknown class.
  EXPECT_TRUE(!CollectFromCode("class {{{", "Foo").found);
}

TEST(Collector, Qualifiers) {
  ClassInfo ci = CollectFromCode(R"(
    namespace std { class string; }
    class Q {
     public:
      std::string Name() const;
      int Safe() noexcept;
      int Both() const noexcept;
    };)", "Q");
  EXPECT_TRUE(ci.found);
  const MethodInfo* name = Find(ci, "Name");
  EXPECT_TRUE(name && name->quals == " const");
  EXPECT_TRUE(name && name->ret == "std::string");
  const MethodInfo* safe = Find(ci, "Safe");
  EXPECT_TRUE(safe && safe->quals == " noexcept");
  const MethodInfo* both = Find(ci, "Both");
  EXPECT_TRUE(both && both->quals == " const noexcept");
}

TEST(Collector, Overloads) {
  ClassInfo ci = CollectFromCode(R"(
    class O {
     public:
      int F(int a);
      int F(double a);
      int F(int a, int b);
    };)", "O");
  EXPECT_EQ(ci.methods.size(), size_t(3));
  EXPECT_TRUE(Find(ci, "F") && Find(ci, "F")->params == "int a");
  EXPECT_TRUE(Find(ci, "F_1") && Find(ci, "F_1")->params == "double a");
  EXPECT_TRUE(Find(ci, "F_2") && Find(ci, "F_2")->params == "int a, int b");
}

TEST(Collector, ExcludedMembers) {
  ClassInfo ci = CollectFromCode(R"(
    class E {
     public:
      E();
      E(const E&) = delete;
      virtual ~E();
      static int St();
      int operator+(int);
      operator bool() const;
      virtual int Pure() = 0;
      virtual int Fin() final;
      template <class T> int Tpl(T);
      int Deleted() = delete;
      int Kept(int);
    };)", "E");
  EXPECT_TRUE(ci.found);
  EXPECT_EQ(ci.methods.size(), size_t(1));
  EXPECT_TRUE(Find(ci, "Kept") != nullptr);
}

TEST(Collector, Parameters) {
  ClassInfo ci = CollectFromCode(R"(
    namespace std { class string; template <class T> class vector; }
    class P {
     public:
      void Unnamed(int, const std::string&);
      void Move(std::string&& s, std::vector<int> v);
      const std::string& Ref(int k);
    };)", "P");
  const MethodInfo* un = Find(ci, "Unnamed");
  EXPECT_TRUE(un && un->params == "int arg0, const std::string & arg1");
  EXPECT_TRUE(un && un->args == "arg0, arg1");
  const MethodInfo* mv = Find(ci, "Move");
  EXPECT_TRUE(mv && mv->args == "std::move(s), v");
  const MethodInfo* ref = Find(ci, "Ref");
  EXPECT_TRUE(ref && ref->ret == "const std::string &");
  // The slot type strips reference and cv qualifiers.
  EXPECT_TRUE(ref && ref->slotType == "std::string");
}

TEST(Collector, SlotTypesDeduplicated) {
  ClassInfo ci = CollectFromCode(R"(
    class S {
     public:
      int A();
      double B();
      int C();
      const int& D();
    };)", "S");
  EXPECT_EQ(ci.slotTypes.size(), size_t(2));
  EXPECT_EQ(Find(ci, "A")->slotIndex, 0);
  EXPECT_EQ(Find(ci, "B")->slotIndex, 1);
  EXPECT_EQ(Find(ci, "C")->slotIndex, 0);
  EXPECT_EQ(Find(ci, "D")->slotIndex, 0);
}

TEST(Collector, NamespaceAndAccess) {
  ClassInfo ci = CollectFromCode(R"(
    namespace outer { namespace inner {
    class N {
     public:
      int Pub();
     protected:
      int Prot();
     private:
      int Priv();
    };
    } }
    class Other { public: int Pub(); };)", "outer::inner::N");
  EXPECT_TRUE(ci.found);
  EXPECT_EQ(ci.name, std::string("N"));
  EXPECT_EQ(ci.qualified, std::string("outer::inner::N"));
  EXPECT_EQ(ci.methods.size(), size_t(3));
  // The unqualified name works too.
  EXPECT_TRUE(CollectFromCode("namespace a { class U { public: int F(); }; }", "U").found);
}

TEST(Collector, VirtualNames) {
  ClassInfo ci = CollectFromCode(R"(
    class V {
     public:
      virtual int Virt();
      int Plain();
      int Plain(int);
    };)", "V");
  EXPECT_EQ(ci.methods.size(), size_t(3));
  EXPECT_EQ(ci.virtualNames.size(), size_t(1));
  EXPECT_EQ(ci.virtualNames[0], std::string("Plain"));
}

TEST(Collector, SkipsMethodsCalledFromHeaderBodies) {
  ClassInfo ci = CollectFromCode(R"(
    class H {
     public:
      int Calc(int x) { return Twice(x) + Inl(x); }
      int Twice(int v) { return v * 2; }
      int Twice(double v);
      int Inl(int v) { return v; }
      virtual int Virt() { return 0; }
      int UsesVirt() { return Virt(); }
      int Free(int v);
      int Out(int v);
    };
    inline int H::Out(int v) { return Free(v); }
    int H::Free(int v) { return v; }
  )", "H");
  EXPECT_TRUE(ci.found);
  // Twice (all overloads) and Inl are called from an in-class body; Free from an inline
  // out-of-class body in the same file.
  EXPECT_EQ(ci.skippedNames.size(), size_t(3));
  EXPECT_TRUE(Find(ci, "Twice") == nullptr);
  EXPECT_TRUE(Find(ci, "Twice_1") == nullptr);
  EXPECT_TRUE(Find(ci, "Inl") == nullptr);
  EXPECT_TRUE(Find(ci, "Free") == nullptr);
  // Calling an already virtual method does not matter; callers themselves stay stubbed.
  EXPECT_TRUE(Find(ci, "Calc") != nullptr);
  EXPECT_TRUE(Find(ci, "Virt") != nullptr);
  EXPECT_TRUE(Find(ci, "UsesVirt") != nullptr);
  EXPECT_TRUE(Find(ci, "Out") != nullptr);
  for (const auto& n : ci.virtualNames) EXPECT_TRUE(n != "Twice" && n != "Inl" && n != "Free");
}

TEST(Collector, DerivedClass) {
  ClassInfo ci = CollectFromCode(R"(
    class Base { public: virtual int Get(); };
    class Derived : public Base { public: int Get() override; int Own(); };
  )", "Derived");
  EXPECT_TRUE(ci.found);
  EXPECT_EQ(ci.methods.size(), size_t(2));
}

// ---- Renderer -----------------------------------------------------------

static ClassInfo SampleInfo() {
  return CollectFromCode(R"(
    namespace ns { class Sample { public: int Calc(int x); void Reset(); }; })", "Sample");
}

TEST(Renderer, ToList) {
  EXPECT_TRUE(ToList({}).empty());
  jinja2::ValuesList l = ToList({"a", "b"});
  EXPECT_EQ(l.size(), size_t(2));
  EXPECT_EQ(l[1].AsString(), std::string("b"));
}

TEST(Renderer, BuildParams) {
  ClassInfo ci = SampleInfo();
  RenderOptions ro;
  jinja2::ValuesMap p = BuildParams(ci, ro);
  EXPECT_EQ(p["class_name"].AsString(), std::string("Sample"));
  EXPECT_EQ(p["qualified_class"].AsString(), std::string("::ns::Sample"));
  EXPECT_EQ(p["stub_class"].AsString(), std::string("SampleStub"));
  EXPECT_EQ(p["stub_header"].AsString(), std::string("SampleStub.h"));
  EXPECT_EQ(p["sut_header"].AsString(), std::string("input.cpp"));
  EXPECT_EQ(p["methods"].AsList().size(), size_t(2));

  ro.suffix = "Mock";
  ro.headerExt = ".hpp";
  ro.sutHeader = "sample.hpp";
  ro.sutSource = "sample_impl.cc";
  p = BuildParams(ci, ro);
  EXPECT_EQ(p["stub_class"].AsString(), std::string("SampleMock"));
  EXPECT_EQ(p["stub_header"].AsString(), std::string("SampleMock.hpp"));
  EXPECT_EQ(p["sut_header"].AsString(), std::string("sample.hpp"));
  EXPECT_EQ(p["sut_source"].AsString(), std::string("sample_impl.cc"));
}

TEST(Renderer, SutSourceOnlyWhenImplementationExists) {
  const fs::path tmp = fs::temp_directory_path() / "stubgen_unit_sut_source";
  fs::remove_all(tmp);
  fs::create_directories(tmp);
  ClassInfo ci = SampleInfo();
  ci.declFile = "Sample.h";
  ci.declDir = tmp.string();
  // Header-only: no Sample.cpp next to the header.
  EXPECT_EQ(BuildParams(ci, RenderOptions{})["sut_source"].AsString(), std::string(""));
  std::ofstream(tmp / "Sample.cpp") << "";
  EXPECT_EQ(BuildParams(ci, RenderOptions{})["sut_source"].AsString(), std::string("Sample.cpp"));
  // An explicit --sut-source always wins.
  RenderOptions ro;
  ro.sutSource = "other.cpp";
  EXPECT_EQ(BuildParams(ci, ro)["sut_source"].AsString(), std::string("other.cpp"));
  fs::remove_all(tmp);
}

TEST(Renderer, ResolveTemplateDir) {
  const fs::path tmp = fs::temp_directory_path() / "stubgen_unit_tpl";
  fs::remove_all(tmp);
  fs::create_directories(tmp / "bin");
  const fs::path exe = tmp / "bin" / "cppstubgen";
  EXPECT_EQ(ResolveTemplateDir("/x/y", exe, "fallback").string(), std::string("/x/y"));
  EXPECT_EQ(ResolveTemplateDir("", exe, "fallback").string(), std::string("fallback"));
  fs::create_directories(tmp / "share/cppstubgenerater/templates");
  EXPECT_EQ(ResolveTemplateDir("", exe, "fallback"), tmp / "share/cppstubgenerater/templates");
  fs::remove_all(tmp);
}

TEST(Renderer, Render) {
  const fs::path tmp = fs::temp_directory_path() / "stubgen_unit_render";
  fs::remove_all(tmp);
  fs::create_directories(tmp);
  const fs::path tdir = STUBGEN_TEMPLATE_DIR;
  jinja2::ValuesMap params = BuildParams(SampleInfo(), RenderOptions{});

  EXPECT_TRUE(Render(tdir / "stub_header.h.j2", params, tmp / "SampleStub.h"));
  EXPECT_TRUE(Render(tdir / "stub_source.cpp.j2", params, tmp / "SampleStub.cpp"));
  EXPECT_TRUE(Render(tdir / "stub_real.cpp.j2", params, tmp / "SampleReal.cpp"));
  const std::string header = ReadFile(tmp / "SampleStub.h");
  EXPECT_TRUE(header.find("SampleStub") != std::string::npos);
  EXPECT_TRUE(header.find("Not stubbed") == std::string::npos);
  EXPECT_TRUE(header.find("Calc") != std::string::npos);
  // No implementation file (sut_source empty): the Real wrapper must not include one.
  const std::string real = ReadFile(tmp / "SampleReal.cpp");
  EXPECT_EQ(real.find("#include", real.find("#include") + 1), std::string::npos);
  EXPECT_TRUE(ReadFile(tmp / "SampleStub.cpp").find("Reset") != std::string::npos);

  // A custom template is rendered with the given parameters.
  {
    std::ofstream(tmp / "t.j2") << "{{ class_name }}:{% for m in methods %}{{ m.id }},{% endfor %}";
  }
  EXPECT_TRUE(Render(tmp / "t.j2", params, tmp / "t.out"));
  EXPECT_EQ(ReadFile(tmp / "t.out"), std::string("Sample:Calc,Reset,"));

  // Failure paths: missing template, broken template, runtime error, unwritable output.
  EXPECT_TRUE(!Render(tmp / "missing.j2", params, tmp / "x.out"));
  { std::ofstream(tmp / "bad.j2") << "{% for %}"; }
  EXPECT_TRUE(!Render(tmp / "bad.j2", params, tmp / "x.out"));
  EXPECT_TRUE(!Render(tmp / "t.j2", params, tmp / "no_such_dir" / "x.out"));
  fs::remove_all(tmp);
}


// ---- Free functions -----------------------------------------------------

TEST(FunctionCollector, OverloadsAndNamespace) {
  FunctionInfo fi = CollectFunctionFromCode(R"(
    namespace a { namespace b {
    int Read(int id);
    int Read(int id);
    void Read(const char* name);
    inline int Read(double d) { return 0; }
    template <class T> T Read(T);
    struct S { int Read(int); };
    }
    namespace { int Read(char); }
    }
    int Read(long);)", "a::b::Read");
  ASSERT_TRUE(fi.found);
  EXPECT_EQ(fi.name, std::string("Read"));
  EXPECT_EQ(fi.qualified, std::string("a::b::Read"));
  EXPECT_EQ(fi.namespaces, (std::vector<std::string>{"a", "b"}));
  ASSERT_EQ(fi.methods.size(), size_t(3));  // the redeclaration, template and member are skipped
  EXPECT_EQ(fi.methods[0].id, std::string("Call"));
  EXPECT_EQ(fi.methods[1].id, std::string("Call_1"));
  EXPECT_TRUE(fi.methods[1].isVoid);
  EXPECT_EQ(fi.slotTypes.size(), size_t(1));
  EXPECT_TRUE(!CollectFunctionFromCode("int F();", "G").found);
  // Unqualified names work; static, variadic and anonymous-namespace functions are not stubbed.
  EXPECT_TRUE(CollectFunctionFromCode("namespace n { int F(); }", "F").found);
  EXPECT_TRUE(!CollectFunctionFromCode("static int F();", "F").found);
  EXPECT_TRUE(!CollectFunctionFromCode("int F(int, ...);", "F").found);
  EXPECT_TRUE(!CollectFunctionFromCode("namespace { int F(); }", "F").found);
}

TEST(Renderer, FunctionStub) {
  const fs::path tmp = fs::temp_directory_path() / "stubgen_unit_function";
  fs::remove_all(tmp);
  fs::create_directories(tmp);
  FunctionInfo fi = CollectFunctionFromCode("namespace n { int Get(int k); void Put(); }", "n::Get");
  jinja2::ValuesMap p = BuildFunctionParams(fi, RenderOptions{});
  EXPECT_EQ(p["stub_name"].AsString(), std::string("GetStub"));
  EXPECT_EQ(p["namespaces"].AsList().size(), size_t(1));
  const fs::path tdir = STUBGEN_TEMPLATE_DIR;
  ASSERT_TRUE(Render(tdir / "stub_function.h.j2", p, tmp / "GetStub.h"));
  ASSERT_TRUE(Render(tdir / "stub_function.cpp.j2", p, tmp / "GetStub.cpp"));
  const std::string h = ReadFile(tmp / "GetStub.h");
  EXPECT_TRUE(h.find("namespace n {") != std::string::npos);
  EXPECT_TRUE(h.find("int GetStub(int k);") != std::string::npos);
  EXPECT_TRUE(h.find("#define Get GetStub") != std::string::npos);
  EXPECT_TRUE(ReadFile(tmp / "GetStub.cpp").find("int GetStub(int k) {") != std::string::npos);
  fs::remove_all(tmp);
}
