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
  lexer.cpp
  mugen_c_compiler.cpp
  parser.cpp
  assembly_constructs.cpp
  code_emission.cpp
)
