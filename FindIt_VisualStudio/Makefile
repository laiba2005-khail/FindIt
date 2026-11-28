# FindIt - four source file pairs: DataStructures, CampusGraph, Services, Application
CXX      ?= g++
CXXFLAGS ?= -std=c++11 -Wall -Wextra -O2
SRC      := src/DataStructures.cpp src/CampusGraph.cpp src/Services.cpp src/Application.cpp
TESTS    := tests/structure_tests tests/matching_tests tests/graph_tests tests/workflow_tests tests/visual_tests

all: findit

findit: $(SRC)
	$(CXX) $(CXXFLAGS) -o $@ $^

# the tests have their own main() (FINDIT_NO_MAIN hides the application's) and use <filesystem> -> C++17
tests/%: tests/%.cpp $(SRC)
	$(CXX) -std=c++17 -Wall -Wextra -O2 -DFINDIT_NO_MAIN -Isrc -o $@ $^

test: $(TESTS)
	@for t in $(TESTS); do echo "== $$t"; ./$$t || exit 1; done
	@echo "ALL TEST SUITES PASSED"

sanitize:
	$(CXX) -std=c++11 -g -fsanitize=address,undefined -Wall -Wextra -o findit_asan $(SRC)

clean:
	rm -f findit findit.exe findit_asan $(TESTS) *.o

.PHONY: all test sanitize clean
