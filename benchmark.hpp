#ifndef BENCHMARK_HPP
#define BENCHMARK_HPP


#include "DynamicArray.hpp"
#include "Person.hpp"

#include <cstddef>


enum class DataOrder {
	SORTED,
	REVERSE,
	RANDOM
};

const char* orderToString(DataOrder order);
DynamicArray<Student> generateStudents(size_t count, DataOrder order);
void runBenchmarks();


#endif