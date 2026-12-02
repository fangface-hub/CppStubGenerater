# Built in place: the CI job configures and builds the tree before running
#   rpmbuild -bb --build-in-place --define "pkg_version X.Y.Z" packaging/cppstubgenerater.spec
%global debug_package %{nil}
Name:           cppstubgenerater
Version:        %{pkg_version}
Release:        1%{?dist}
Summary:        C++ unit test stub generator (Clang LibTooling + Jinja2Cpp)
License:        MIT
URL:            https://github.com/fangface-hub/CppStubGenerater

%description
Generates stub, real-SUT wrapper and header files for C++ unit tests
using Clang LibTooling and Jinja2 templates.

%prep

%build

%install
cmake --install %{_builddir}/build --prefix %{buildroot}%{_prefix} --strip

%files
%{_bindir}/cppstubgen
%{_datadir}/cppstubgenerater
%{_datadir}/doc/cppstubgenerater
%{_mandir}/man1/cppstubgen.1*
%{_mandir}/*/man1/cppstubgen.1*
