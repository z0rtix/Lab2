#include "menu.hpp"
#include "benchmark.hpp"
#include "DynamicArray.hpp"
#include "HashTableChaining.hpp"
#include "Interfaces.hpp"
#include "Person.hpp"
#include "SortedSequence.hpp"
#include "tests.hpp"

#include <chrono>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <limits>
#include <string>
#include <utility>


static const char* modeToRussian(SearchMode mode) {
	if (mode == SearchMode::HALF) return "Пополам (1:1)";
	if (mode == SearchMode::GOLDEN_RATIO) return "Золотое сечение";
	if (mode == SearchMode::FIBONACCI) return "Числа Фибоначчи";
	return "Пропорция p:q";
}

static const char* orderToRussianLabel(DataOrder order) {
	if (order == DataOrder::SORTED) return "по возрастанию";
	if (order == DataOrder::REVERSE) return "в обратном порядке";
	return "случайный";
}

static bool readInt(const char* prompt, int& outValue) {
	while (true) {
		std::cout << prompt;
		if (std::cin >> outValue) {
			return true;
		}
		if (std::cin.eof()) {
			return false;
		}
		std::cin.clear();
		std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
		std::cout << "Ошибка: введите целое число.\n";
	}
}

static bool readDouble(const char* prompt, double& outValue) {
	while (true) {
		std::cout << prompt;
		if (std::cin >> outValue) {
			return true;
		}
		if (std::cin.eof()) {
			return false;
		}
		std::cin.clear();
		std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
		std::cout << "Ошибка: введите число.\n";
	}
}

static void addToLastNameIndex(
	const std::string& lastName,
	size_t pos,
	IDictionary<std::string, DynamicArray<size_t>>& index
) {
	if (index.containsKey(lastName)) {
		index.get(lastName).pushBack(pos);
	} else {
		DynamicArray<size_t> positions;
		positions.pushBack(pos);
		std::string key = lastName;
		index.add(std::move(key), std::move(positions));
	}
}

static void addStudentToIndexes(
	const Student& st,
	size_t pos,
	HashTableChaining<PersonID, size_t>& hashIdIndex,
	SortedSeqDictionary<PersonID, size_t>& sortedIdIndex,
	HashTableChaining<std::string, DynamicArray<size_t>>& hashNameIndex,
	SortedSeqDictionary<std::string, DynamicArray<size_t>>& sortedNameIndex
) {
	hashIdIndex.add(st.getID(), pos);
	sortedIdIndex.add(st.getID(), pos);
	addToLastNameIndex(st.getLastName(), pos, hashNameIndex);
	addToLastNameIndex(st.getLastName(), pos, sortedNameIndex);
}

static void rebuildAllIndexes(
	const DynamicArray<Student>& students,
	HashTableChaining<PersonID, size_t>& hashIdIndex,
	SortedSeqDictionary<PersonID, size_t>& sortedIdIndex,
	HashTableChaining<std::string, DynamicArray<size_t>>& hashNameIndex,
	SortedSeqDictionary<std::string, DynamicArray<size_t>>& sortedNameIndex
) {
	hashIdIndex.clear();
	sortedIdIndex.clear();
	hashNameIndex.clear();
	sortedNameIndex.clear();
	for (size_t i = 0; i < students.getSize(); i++) {
		addStudentToIndexes(students[i], i, hashIdIndex, sortedIdIndex, hashNameIndex, sortedNameIndex);
	}
}

void runMenu() {
	DynamicArray<Student> students = generateStudents(15, DataOrder::RANDOM);
	SearchMode currentMode = SearchMode::HALF;
	size_t ratioP = 1;
	size_t ratioQ = 1;

	HashTableChaining<PersonID, size_t> hashIdIndex;
	SortedSeqDictionary<PersonID, size_t> sortedIdIndex(currentMode, ratioP, ratioQ);
	HashTableChaining<std::string, DynamicArray<size_t>> hashNameIndex;
	SortedSeqDictionary<std::string, DynamicArray<size_t>> sortedNameIndex(currentMode, ratioP, ratioQ);

	rebuildAllIndexes(students, hashIdIndex, sortedIdIndex, hashNameIndex, sortedNameIndex);

	while (true) {
		std::cout << "\n================ МЕНЮ (ХЕШ-ТАБЛИЦА И БИНАРНЫЙ ПОИСК) ================\n";
		std::cout << "Студентов в базе: " << students.getSize() << " | Режим бинпоиска: " << modeToRussian(currentMode);
		if (currentMode == SearchMode::RATIO) {
			std::cout << " (" << ratioP << ":" << ratioQ << ")";
		}
		std::cout << "\n---------------------------------------------------------------------\n";
		std::cout << "1. Сгенерировать набор студентов (размер и порядок)\n";
		std::cout << "2. Добавить студента вручную\n";
		std::cout << "3. Показать список студентов\n";
		std::cout << "4. Поиск студента по PersonID (сравнение структур)\n";
		std::cout << "5. Поиск студентов по фамилии (индекс однофамильцев)\n";
		std::cout << "6. Сменить режим бинарного поиска (1:1 / золотое / Фибоначчи / p:q)\n";
		std::cout << "7. Показать состояние структур (размер, емкость, load factor)\n";
		std::cout << "8. Демонстрация итераторов (обход первых 10 записей индексов)\n";
		std::cout << "9. Запустить модульные тесты (16 блоков)\n";
		std::cout << "10. Запустить бенчмарк (хеш-таблица и 4 режима бинпоиска + benchmarks.csv)\n";
		std::cout << "0. Выход\n";
		std::cout << "---------------------------------------------------------------------\n";

		int choice = -1;
		if (!readInt("Выберите пункт: ", choice)) {
			break;
		}

		if (choice == 0) {
			std::cout << "Выход из программы.\n";
			break;
		} else if (choice == 1) {
			int count = 0;
			int orderChoice = 0;
			if (!readInt("Количество студентов (1..100000): ", count)) break;
			if (count < 1 || count > 100000) {
				std::cout << "Ошибка: число должно быть от 1 до 100000.\n";
				continue;
			}
			if (!readInt("Порядок (1 - по возрастанию, 2 - обратный, 3 - случайный): ", orderChoice)) break;
			if (orderChoice < 1 || orderChoice > 3) {
				std::cout << "Ошибка: выберите 1, 2 или 3.\n";
				continue;
			}
			DataOrder order = DataOrder::RANDOM;
			if (orderChoice == 1) order = DataOrder::SORTED;
			else if (orderChoice == 2) order = DataOrder::REVERSE;

			students = generateStudents(static_cast<size_t>(count), order);
			rebuildAllIndexes(students, hashIdIndex, sortedIdIndex, hashNameIndex, sortedNameIndex);
			std::cout << "Сгенерировано " << students.getSize() << " студентов (порядок: " << orderToRussianLabel(order) << "). Индексы перестроены.\n";
		} else if (choice == 2) {
			int series = 0;
			int number = 0;
			if (!readInt("Серия ID (число): ", series)) break;
			if (!readInt("Номер ID (число): ", number)) break;
			PersonID newId(series, number);
			if (hashIdIndex.containsKey(newId)) {
				std::cout << "Ошибка: студент с таким PersonID уже существует.\n";
				continue;
			}

			std::string firstName;
			std::string lastName;
			double gpa = 0.0;
			std::cout << "Имя (латиницей, без пробелов): ";
			if (!(std::cin >> firstName)) break;
			std::cout << "Фамилия (латиницей, без пробелов): ";
			if (!(std::cin >> lastName)) break;
			if (!readDouble("Средний балл (GPA): ", gpa)) break;

			size_t pos = students.getSize();
			students.pushBack(Student(newId, firstName, lastName, gpa));
			addStudentToIndexes(students[pos], pos, hashIdIndex, sortedIdIndex, hashNameIndex, sortedNameIndex);
			std::cout << "Добавлен студент: " << students[pos] << "\n";
		} else if (choice == 3) {
			if (students.isEmpty()) {
				std::cout << "Список студентов пуст.\n";
				continue;
			}
			int limit = 20;
			if (!readInt("Сколько записей показать (0 - все): ", limit)) break;
			if (limit < 0) {
				std::cout << "Ошибка: число не может быть отрицательным.\n";
				continue;
			}
			size_t toShow = students.getSize();
			if (limit > 0 && static_cast<size_t>(limit) < toShow) {
				toShow = static_cast<size_t>(limit);
			}
			for (size_t i = 0; i < toShow; i++) {
				std::cout << "  " << i << ": " << students[i] << "\n";
			}
			if (toShow < students.getSize()) {
				std::cout << "  ... (и еще " << (students.getSize() - toShow) << " записей)\n";
			}
		} else if (choice == 4) {
			int series = 0;
			int number = 0;
			if (!readInt("Серия ID: ", series)) break;
			if (!readInt("Номер ID: ", number)) break;
			PersonID key(series, number);

			std::chrono::steady_clock::time_point t1 = std::chrono::steady_clock::now();
			bool inHash = hashIdIndex.containsKey(key);
			size_t hashIdx = inHash ? hashIdIndex.get(key) : 0;
			std::chrono::steady_clock::time_point t2 = std::chrono::steady_clock::now();

			std::chrono::steady_clock::time_point t3 = std::chrono::steady_clock::now();
			bool inSorted = sortedIdIndex.containsKey(key);
			size_t sortedIdx = inSorted ? sortedIdIndex.get(key) : 0;
			std::chrono::steady_clock::time_point t4 = std::chrono::steady_clock::now();

			long long hashNs = std::chrono::duration_cast<std::chrono::nanoseconds>(t2 - t1).count();
			long long sortedNs = std::chrono::duration_cast<std::chrono::nanoseconds>(t4 - t3).count();

			if (inHash) {
				std::cout << "[Хеш-таблица]      Найден (индекс " << hashIdx << ", " << hashNs << " нс): " << students[hashIdx] << "\n";
			} else {
				std::cout << "[Хеш-таблица]      Не найден (" << hashNs << " нс)\n";
			}
			if (inSorted) {
				std::cout << "[Бинарный поиск]   Найден (индекс " << sortedIdx << ", " << sortedNs << " нс): " << students[sortedIdx] << "\n";
			} else {
				std::cout << "[Бинарный поиск]   Не найден (" << sortedNs << " нс)\n";
			}
		} else if (choice == 5) {
			std::string lastName;
			std::cout << "Фамилия (например, Morozov): ";
			if (!(std::cin >> lastName)) break;

			std::cout << "[Хеш-таблица] ";
			if (hashNameIndex.containsKey(lastName)) {
				const DynamicArray<size_t>& list = hashNameIndex.get(lastName);
				std::cout << "Найдено записей: " << list.getSize() << "\n";
				size_t toShow = list.getSize() > 15 ? 15 : list.getSize();
				for (size_t i = 0; i < toShow; i++) {
					std::cout << "  " << students[list[i]] << "\n";
				}
				if (toShow < list.getSize()) {
					std::cout << "  ... (и еще " << (list.getSize() - toShow) << " записей)\n";
				}
			} else {
				std::cout << "Записи не найдены.\n";
			}

			std::cout << "[Бинарный поиск] ";
			if (sortedNameIndex.containsKey(lastName)) {
				std::cout << "Найдено записей: " << sortedNameIndex.get(lastName).getSize() << "\n";
			} else {
				std::cout << "Записи не найдены.\n";
			}
		} else if (choice == 6) {
			int modeChoice = 0;
			if (!readInt("Режим (1 - Пополам, 2 - Золотое сечение, 3 - Фибоначчи, 4 - Пропорция p:q): ", modeChoice)) break;
			if (modeChoice == 1) {
				currentMode = SearchMode::HALF;
				ratioP = 1;
				ratioQ = 1;
			} else if (modeChoice == 2) {
				currentMode = SearchMode::GOLDEN_RATIO;
				ratioP = 1;
				ratioQ = 1;
			} else if (modeChoice == 3) {
				currentMode = SearchMode::FIBONACCI;
				ratioP = 1;
				ratioQ = 1;
			} else if (modeChoice == 4) {
				int p = 0;
				int q = 0;
				if (!readInt("Введите p (> 0): ", p)) break;
				if (!readInt("Введите q (> 0): ", q)) break;
				if (p <= 0 || q <= 0) {
					std::cout << "Ошибка: p и q должны быть больше нуля.\n";
					continue;
				}
				currentMode = SearchMode::RATIO;
				ratioP = static_cast<size_t>(p);
				ratioQ = static_cast<size_t>(q);
			} else {
				std::cout << "Неизвестный режим.\n";
				continue;
			}
			sortedIdIndex.setSearchMode(currentMode, ratioP, ratioQ);
			sortedNameIndex.setSearchMode(currentMode, ratioP, ratioQ);
			std::cout << "Установлен режим: " << modeToRussian(currentMode) << "\n";
		} else if (choice == 7) {
			std::cout << std::fixed << std::setprecision(2);
			std::cout << "\n--- Состояние индексов по PersonID ---\n";
			std::cout << "HashTableChaining:   элементов = " << hashIdIndex.getCount()
			          << ", корзин = " << hashIdIndex.getCapacity()
			          << ", load factor = " << hashIdIndex.getLoadFactor() << "\n";
			std::cout << "SortedSeqDictionary: элементов = " << sortedIdIndex.getCount()
			          << ", емкость буфера = " << sortedIdIndex.getCapacity()
			          << ", режим = " << modeToRussian(sortedIdIndex.getSearchMode()) << "\n";
		} else if (choice == 8) {
			std::cout << "\n--- Обход через IIterator: HashTableChaining (порядок корзин) ---\n";
			UnqPtr<IIterator<Pair<PersonID, size_t>>> hashIt = hashIdIndex.getIterator();
			size_t shown = 0;
			while (hashIt->next() && shown < 10) {
				Pair<PersonID, size_t> item = hashIt->getCurrentItem();
				std::cout << "  " << students[item.value] << "\n";
				shown++;
			}

			std::cout << "\n--- Обход через IIterator: SortedSeqDictionary (строго по возрастанию ID) ---\n";
			UnqPtr<IIterator<Pair<PersonID, size_t>>> sortedIt = sortedIdIndex.getIterator();
			shown = 0;
			while (sortedIt->next() && shown < 10) {
				Pair<PersonID, size_t> item = sortedIt->getCurrentItem();
				std::cout << "  " << students[item.value] << "\n";
				shown++;
			}
		} else if (choice == 9) {
			runAllTests();
		} else if (choice == 10) {
			runBenchmarks();
		} else {
			std::cout << "Неизвестный пункт меню.\n";
		}
	}
}