CXX := clang++
CXXFLAGS := -std=c++20 -Wall -Wextra

.PHONY: clean all

all: book

book: book.cpp
	@$(CXX) $(CXXFLAGS) $^ -o $@

clean:
	@rm -rf book