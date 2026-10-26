cmake_minimum_required(VERSION 3.31)

project(
  mugen_c_compiler
  VERSION 1.0.0
  LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 26)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)


add_executable(
  mugen_c_compiler
  src/lexer.cpp
  mugen_c_compiler.cpp
  src/parser.cpp
  src/assembly_constructs.cpp
  src/code_emission.cpp
  src/tacky.cpp
  src/semantic_analysis.cpp
)

target_include_directories(mugen_c_compiler PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
