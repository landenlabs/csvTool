# Copyright (C) 2019-2026 Dennis Lang (landenlabs@gmail.com)
# Licensed under the Apache License, Version 2.0, see LICENSE file.

# Uses make's default compiler, override with:  make CXX=clang++
CXXFLAGS = -std=c++11 -O2

ifeq ($(OS),Windows_NT)
EXE = .exe
endif

all: csvTool$(EXE) tester$(EXE)

csvTool$(EXE): main.cpp csvtool.h
	$(CXX) $(CXXFLAGS) main.cpp -o $@

tester$(EXE): tester.cpp csvtool.h catch.hpp
	$(CXX) $(CXXFLAGS) tester.cpp -o $@

# Tests open ./data/*.csv so run from the project root.
test: tester$(EXE)
	cd .. && ./csvTool/tester$(EXE)

clean:
	rm -f csvTool$(EXE) tester$(EXE) *.o

.PHONY: all test clean
