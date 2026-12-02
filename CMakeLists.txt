cmake_minimum_required(VERSION 3.16)
file(STRINGS VERSION STUBGEN_VERSION LIMIT_COUNT 1)
project(CppStubGenerater VERSION ${STUBGEN_VERSION} LANGUAGES C CXX)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS VERSION)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(LLVM REQUIRED CONFIG)
find_package(Clang REQUIRED CONFIG)

set(JINJA2CPP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(JINJA2CPP_INSTALL OFF CACHE BOOL "" FORCE)
set(JINJA2CPP_STRICT_WARNINGS OFF CACHE BOOL "" FORCE)
add_subdirectory(third_party/Jinja2Cpp EXCLUDE_FROM_ALL)

option(STUBGEN_COVERAGE "Build with gcov coverage instrumentation" OFF)

add_library(stubgen_core STATIC src/collector.cpp src/renderer.cpp)
target_include_directories(stubgen_core PUBLIC src)
target_include_directories(stubgen_core SYSTEM PUBLIC ${LLVM_INCLUDE_DIRS} ${CLANG_INCLUDE_DIRS})
if(NOT LLVM_ENABLE_RTTI)
  target_compile_options(stubgen_core PUBLIC -fno-rtti)
endif()
target_link_libraries(stubgen_core PUBLIC clang-cpp LLVM jinja2cpp)
if(STUBGEN_COVERAGE)
  # Only our own sources are instrumented, not the third-party libraries.
  target_compile_options(stubgen_core PRIVATE --coverage -O0 -g)
  target_link_options(stubgen_core PUBLIC --coverage)
endif()

add_executable(cppstubgen src/main.cpp)
target_link_libraries(cppstubgen PRIVATE stubgen_core)
target_compile_definitions(cppstubgen PRIVATE
  STUBGEN_DEFAULT_TEMPLATE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/templates"
  STUBGEN_VERSION="${PROJECT_VERSION}")
if(STUBGEN_COVERAGE)
  target_compile_options(cppstubgen PRIVATE --coverage -O0 -g)
endif()

install(TARGETS cppstubgen RUNTIME DESTINATION bin)
install(DIRECTORY templates/ DESTINATION share/cppstubgenerater/templates)
install(DIRECTORY third_party_licenses/ DESTINATION share/doc/cppstubgenerater/licenses)
install(FILES LICENSE DESTINATION share/doc/cppstubgenerater)
install(FILES docs/man1/cppstubgen.1 DESTINATION share/man/man1)
foreach(lang ja de fr it ko zh_CN)
  install(FILES docs/${lang}/man1/cppstubgen.1 DESTINATION share/man/${lang}/man1)
endforeach()

enable_testing()
add_executable(unit_tests tests/unit_tests.cpp)
find_package(GTest REQUIRED)
target_link_libraries(unit_tests PRIVATE stubgen_core GTest::gtest GTest::gtest_main)
target_compile_definitions(unit_tests PRIVATE
  STUBGEN_TEMPLATE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/templates")
add_test(NAME unit COMMAND unit_tests)
add_test(NAME e2e COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/tools/e2e_test.sh
         $<TARGET_FILE:cppstubgen> ${CMAKE_CURRENT_SOURCE_DIR})
