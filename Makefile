CXX_FLAGS_FINAL = -Wall -Wextra -std=c++23 -O2
CXX_FLAGS_DEBUG = -Wall -Wextra -std=c++23
CXX_FLAGS = $(CXX_FLAGS_FINAL)

.PHONY: all, clean

all: unit_tests strong_example

clean:
	rm -f unit_tests
	rm -f strong_example

unit_tests: unit_tests.cpp strong.h
	g++ $(CXX_FLAGS) unit_tests.cpp -o unit_tests

strong_example: strong_example.cpp strong.h
	g++ $(CXX_FLAGS) strong_example.cpp -o strong_example
