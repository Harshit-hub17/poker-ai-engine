CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -Iinclude

all: poker

poker: src/HandEvaluator.cpp src/MonteCarlo.cpp src/PokerEngine.cpp src/main.cpp
	$(CXX) $(CXXFLAGS) $^ -o poker

test: src/HandEvaluator.cpp src/MonteCarlo.cpp tests/tests.cpp
	$(CXX) $(CXXFLAGS) $^ -o run_tests
	./run_tests

clean:
	rm -f poker run_tests
