# Copyright (C) 2019-2026 Dennis Lang (landenlabs@gmail.com)
# Licensed under the Apache License, Version 2.0, see LICENSE file.

cmake_minimum_required(VERSION 3.10)
project(csvTool CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release)
endif()

if(MSVC)
  add_compile_options(/utf-8 /EHsc)
endif()

add_executable(csvTool csvTool/main.cpp csvTool/csvtool.h)

enable_testing()
add_executable(tester csvTool/tester.cpp csvTool/csvtool.h csvTool/catch.hpp)
# Tests open ./data/*.csv
add_test(NAME tester COMMAND tester WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
add_test(NAME missing_file COMMAND csvTool no-such-file.csv)
add_test(NAME no_arguments COMMAND csvTool)
set_tests_properties(missing_file no_arguments PROPERTIES WILL_FAIL TRUE TIMEOUT 10)
