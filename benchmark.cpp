#include "benchmark.hpp"
#include "HashTableChaining.hpp"
#include "SortedSequence.hpp"

#include <chrono>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <string>
#include <utility>


const char* orderToString(DataOrder order) {
	if (order == DataOrder::SORTED) return "Sorted";
	if (order == DataOrder::REVERSE) return "Reverse";
	return "Random";
}

DynamicArray<Student> generateStudents(size_t count, DataOrder order) {
	static const char* firstNames[] = {
		"Alex", "Boris", "Denis", "Dmitry", "Egor",
		"Fedor", "Kirill", "Maxim", "Oleg", "Pavel",
		"Anna", "Daria", "Elena", "Maria", "Olga"
	};
	static const char* lastNames[] = {
		"Belov", "Volkov", "Gromov", "Egorov", "Zhukov",
		"Kozlov", "Lebedev", "Makarov", "Morozov", "Novikov",
		"Orlov", "Popov", "Sokolov", "Fedorov", "Tsvetkov"
	};

	DynamicArray<Student> result(count);
	for (size_t i = 0; i < count; i++) {
		int series = 1000 + static_cast<int>(i / 1000);
		int number = static_cast<int>(i % 1000) + 1;
		double gpa = 3.0 + static_cast<double>(i % 21) * 0.1;
		result.pushBack(Student(
			PersonID(series, number),
			firstNames[i % 15],
			lastNames[(i * 7 + 3) % 15],
			gpa
		));
	}

	if (order == DataOrder::REVERSE) {
		for (size_t i = 0; i < count / 2; i++) {
			Student tmp = std::move(result[i]);
			result[i] = std::move(result[count - 1 - i]);
			result[count - 1 - i] = std::move(tmp);
		}
	} else if (order == DataOrder::RANDOM && count > 1) {
		std::mt19937 rng(42);
		for (size_t i = count - 1; i > 0; i--) {
			std::uniform_int_distribution<size_t> dist(0, i);
			size_t j = dist(rng);
			Student tmp = std::move(result[i]);
			result[i] = std::move(result[j]);
			result[j] = std::move(tmp);
		}
	}

	return result;
}

static long long measureBuild(IDictionary<PersonID, size_t>& dict, const DynamicArray<Student>& students) {
	auto t1 = std::chrono::steady_clock::now();
	for (size_t i = 0; i < students.getSize(); i++) {
		dict.add(students[i].getID(), i);
	}
	auto t2 = std::chrono::steady_clock::now();
	return std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count();
}

static long long measureSearch(IDictionary<PersonID, size_t>& dict, const DynamicArray<PersonID>& queries, size_t& checksum) {
	size_t sum = 0;
	auto t1 = std::chrono::steady_clock::now();
	for (size_t i = 0; i < queries.getSize(); i++) {
		sum += dict.get(queries[i]);
	}
	auto t2 = std::chrono::steady_clock::now();
	checksum = sum;
	return std::chrono::duration_cast<std::chrono::microseconds>(t2 - t1).count();
}

void runBenchmarks() {
	std::ofstream csv("benchmarks.csv");
	if (!csv.is_open()) {
		std::cout << "Ошибка: не удалось открыть benchmarks.csv\n";
		return;
	}
	csv << "Stage,Order,Size,HashTableUs,SortedHalfUs,SortedGoldenUs,SortedFibUs,SortedRatio1to3Us\n";

	std::ios_base::fmtflags savedFlags = std::cout.flags();

	std::cout << "\n=== Этап 1: построение индекса (вставка N элементов, мкс) ===\n";
	std::cout << std::left << std::setw(8) << "N"
	          << std::setw(10) << "Order"
	          << std::right << std::setw(12) << "Hash"
	          << std::setw(12) << "Half"
	          << std::setw(12) << "Golden"
	          << std::setw(12) << "Fibonacci"
	          << std::setw(12) << "Ratio 1:3" << "\n";
	std::cout << std::string(78, '-') << "\n";

	const size_t buildSizes[] = { 2000, 5000, 10000, 15000, 20000 };
	const DataOrder orders[] = { DataOrder::SORTED, DataOrder::REVERSE, DataOrder::RANDOM };

	for (size_t o = 0; o < 3; o++) {
		DataOrder order = orders[o];
		for (size_t s = 0; s < 5; s++) {
			size_t n = buildSizes[s];
			DynamicArray<Student> data = generateStudents(n, order);

			HashTableChaining<PersonID, size_t> hashDict;
			SortedSeqDictionary<PersonID, size_t> halfDict(SearchMode::HALF);
			SortedSeqDictionary<PersonID, size_t> goldenDict(SearchMode::GOLDEN_RATIO);
			SortedSeqDictionary<PersonID, size_t> fibDict(SearchMode::FIBONACCI);
			SortedSeqDictionary<PersonID, size_t> ratioDict(SearchMode::RATIO, 1, 3);

			long long tHash = measureBuild(hashDict, data);
			long long tHalf = measureBuild(halfDict, data);
			long long tGolden = measureBuild(goldenDict, data);
			long long tFib = measureBuild(fibDict, data);
			long long tRatio = measureBuild(ratioDict, data);

			std::cout << std::left << std::setw(8) << n
			          << std::setw(10) << orderToString(order)
			          << std::right << std::setw(12) << tHash
			          << std::setw(12) << tHalf
			          << std::setw(12) << tGolden
			          << std::setw(12) << tFib
			          << std::setw(12) << tRatio << "\n";

			csv << "Build," << orderToString(order) << "," << n << ","
			    << tHash << "," << tHalf << "," << tGolden << "," << tFib << "," << tRatio << "\n";
		}
		std::cout << std::string(78, '-') << "\n";
	}

	std::cout << "\n=== Этап 2: поиск (100000 случайных запросов, мкс) ===\n";
	std::cout << std::left << std::setw(10) << "N"
	          << std::right << std::setw(12) << "Hash"
	          << std::setw(12) << "Half"
	          << std::setw(12) << "Golden"
	          << std::setw(12) << "Fibonacci"
	          << std::setw(12) << "Ratio 1:3" << "\n";
	std::cout << std::string(70, '-') << "\n";

	const size_t searchSizes[] = { 10000, 25000, 50000, 100000 };
	const size_t queryCount = 100000;

	for (size_t s = 0; s < 4; s++) {
		size_t n = searchSizes[s];
		DynamicArray<Student> data = generateStudents(n, DataOrder::SORTED);

		DynamicArray<PersonID> queries(queryCount);
		std::mt19937 rng(777);
		std::uniform_int_distribution<size_t> dist(0, n - 1);
		for (size_t i = 0; i < queryCount; i++) {
			queries.pushBack(data[dist(rng)].getID());
		}

		HashTableChaining<PersonID, size_t> hashDict;
		SortedSeqDictionary<PersonID, size_t> halfDict(SearchMode::HALF);
		SortedSeqDictionary<PersonID, size_t> goldenDict(SearchMode::GOLDEN_RATIO);
		SortedSeqDictionary<PersonID, size_t> fibDict(SearchMode::FIBONACCI);
		SortedSeqDictionary<PersonID, size_t> ratioDict(SearchMode::RATIO, 1, 3);

		for (size_t i = 0; i < n; i++) {
			PersonID id = data[i].getID();
			hashDict.add(id, i);
			halfDict.add(id, i);
			goldenDict.add(id, i);
			fibDict.add(id, i);
			ratioDict.add(id, i);
		}

		size_t s1 = 0, s2 = 0, s3 = 0, s4 = 0, s5 = 0;
		long long tHash = measureSearch(hashDict, queries, s1);
		long long tHalf = measureSearch(halfDict, queries, s2);
		long long tGolden = measureSearch(goldenDict, queries, s3);
		long long tFib = measureSearch(fibDict, queries, s4);
		long long tRatio = measureSearch(ratioDict, queries, s5);

		if (s1 != s2 || s2 != s3 || s3 != s4 || s4 != s5) {
			std::cout << "Ошибка: не совпала контрольная сумма поиска!\n";
		}

		std::cout << std::left << std::setw(10) << n
		          << std::right << std::setw(12) << tHash
		          << std::setw(12) << tHalf
		          << std::setw(12) << tGolden
		          << std::setw(12) << tFib
		          << std::setw(12) << tRatio << "\n";

		csv << "Search100k,Sorted," << n << ","
		    << tHash << "," << tHalf << "," << tGolden << "," << tFib << "," << tRatio << "\n";
	}
	std::cout << std::string(70, '-') << "\n";
	std::cout.flags(savedFlags);

	csv.close();
	std::cout << "\nРезультаты сохранены в benchmarks.csv\n";
}