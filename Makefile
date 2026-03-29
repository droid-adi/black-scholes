CXX      := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude

.PHONY: all test examples clean

all: bs_pricer

bs_pricer: src/main.cpp include/black_scholes.hpp
	$(CXX) $(CXXFLAGS) src/main.cpp -o $@

test: tests/test_bs.cpp include/black_scholes.hpp
	$(CXX) $(CXXFLAGS) tests/test_bs.cpp -o test_bs
	./test_bs

examples: examples/vol_surface.cpp include/black_scholes.hpp
	$(CXX) $(CXXFLAGS) examples/vol_surface.cpp -o vol_surface

clean:
	rm -f bs_pricer test_bs vol_surface
