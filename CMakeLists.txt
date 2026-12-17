# TreeGen as a native library. It needs nothing but a C++ 23 compiler, and can be built on its own:
#   cmake -S native/treegen -B native/build-treegen && cmake --build native/build-treegen --config Release
cmake_minimum_required(VERSION 3.28)
project(treegen VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

file(GLOB_RECURSE TREEGEN_SOURCES CONFIGURE_DEPENDS src/*.cpp src/*.hpp)
add_library(treegen STATIC ${TREEGEN_SOURCES})
target_include_directories(treegen PUBLIC include src)
if(MSVC)
  target_compile_options(treegen PUBLIC /permissive- /utf-8 /MP /fp:precise /bigobj PRIVATE /W4)
else()
  target_compile_options(treegen PUBLIC -ffp-contract=off PRIVATE -Wall -Wextra)
endif()

option(TREEGEN_TESTS "Build the comparison with the JavaScript version" ON)
if(TREEGEN_TESTS)
  add_executable(test_treegen tests/test_treegen.cpp)
  target_link_libraries(test_treegen PRIVATE treegen)
endif()
