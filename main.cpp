#include "benchmark.hpp"
#include "menu.hpp"
#include "tests.hpp"

#include <string>


int main(int argc, char* argv[]) {
	if (argc > 1) {
		std::string arg = argv[1];
		if (arg == "--test") {
			return runAllTests();
		}
		if (arg == "--bench") {
			runBenchmarks();
			return 0;
		}
	}
	runMenu();
	return 0;
}