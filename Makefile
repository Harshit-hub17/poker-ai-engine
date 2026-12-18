CXX      = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -Iinclude -MMD -MP

LIB_SRC  = src/HandEvaluator.cpp src/MonteCarlo.cpp src/Payout.cpp src/PokerEngine.cpp
LIB_OBJ  = $(patsubst src/%.cpp,build/%.o,$(LIB_SRC))

all: poker

poker: $(LIB_OBJ) build/main.o
	$(CXX) $(CXXFLAGS) $^ -o $@

run_tests: $(LIB_OBJ) build/tests.o
	$(CXX) $(CXXFLAGS) $^ -o $@

test: run_tests
	./run_tests

# same tests under address + undefined behaviour sanitizers
sanitize:
	$(CXX) -std=c++17 -O1 -g -Wall -Wextra -Iinclude -fsanitize=address,undefined \
		$(LIB_SRC) tests/tests.cpp -o run_tests_san
	./run_tests_san

build/%.o: src/%.cpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -c $< -o $@

build/tests.o: tests/tests.cpp
	@mkdir -p build
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -rf build poker run_tests run_tests_san

-include $(wildcard build/*.d)

.PHONY: all test sanitize clean
