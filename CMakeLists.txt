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

add_executable(cppstubgen src/main.cpp)
target_include_directories(cppstubgen PRIVATE ${LLVM_INCLUDE_DIRS} ${CLANG_INCLUDE_DIRS})
target_compile_definitions(cppstubgen PRIVATE
  STUBGEN_DEFAULT_TEMPLATE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/templates"
  STUBGEN_VERSION="${PROJECT_VERSION}")
if(NOT LLVM_ENABLE_RTTI)
  target_compile_options(cppstubgen PRIVATE -fno-rtti)
endif()
target_link_libraries(cppstubgen PRIVATE clang-cpp LLVM jinja2cpp)

install(TARGETS cppstubgen RUNTIME DESTINATION bin)
install(DIRECTORY templates/ DESTINATION share/cppstubgenerater/templates)
install(DIRECTORY third_party_licenses/ DESTINATION share/doc/cppstubgenerater/licenses)
install(FILES LICENSE DESTINATION share/doc/cppstubgenerater)
install(FILES docs/man1/cppstubgen.1 DESTINATION share/man/man1)
foreach(lang ja de fr it ko zh_CN)
  install(FILES docs/${lang}/man1/cppstubgen.1 DESTINATION share/man/${lang}/man1)
endforeach()

enable_testing()
add_test(NAME e2e COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/tools/e2e_test.sh
         $<TARGET_FILE:cppstubgen> ${CMAKE_CURRENT_SOURCE_DIR})
