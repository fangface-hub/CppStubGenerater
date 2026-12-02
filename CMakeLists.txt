cmake_minimum_required(VERSION 3.16)
project(CppStubGenerater CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(LLVM REQUIRED CONFIG)
find_package(Clang REQUIRED CONFIG)

set(JINJA2CPP_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(JINJA2CPP_INSTALL OFF CACHE BOOL "" FORCE)
set(JINJA2CPP_STRICT_WARNINGS OFF CACHE BOOL "" FORCE)
add_subdirectory(third_party/Jinja2Cpp EXCLUDE_FROM_ALL)

add_executable(stubgen src/main.cpp)
target_include_directories(stubgen PRIVATE ${LLVM_INCLUDE_DIRS} ${CLANG_INCLUDE_DIRS})
target_compile_definitions(stubgen PRIVATE
  STUBGEN_DEFAULT_TEMPLATE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/templates")
if(NOT LLVM_ENABLE_RTTI)
  target_compile_options(stubgen PRIVATE -fno-rtti)
endif()
target_link_libraries(stubgen PRIVATE clang-cpp LLVM jinja2cpp)
