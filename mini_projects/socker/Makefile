CXX := clang++
CXXFLAGS := -std=c++20 -Wall -Wextra
DEPFLAGS := -MMD -MP

.PHONY: all clean

all: house player

house: house.o protocol.o
	@$(CXX) $(CXXFLAGS) $^ -o $@

player: player.o protocol.o
	@$(CXX) $(CXXFLAGS) $^ -o $@

%.o: %.cpp
	@$(CXX) $(CXXFLAGS) $(DEPFLAGS) -c $< -o $@

clean:
	@rm -f *.o *.d house player

-include $(wildcard *.d)