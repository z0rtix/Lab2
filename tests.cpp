#include "tests.hpp"
#include "HashTableChaining.hpp"
#include "SortedSequence.hpp"
#include "Person.hpp"
#include "MemoryTracker.hpp"

#include <cstdlib>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>


static const char* GREEN = "\033[32m";
static const char* RESET = "\033[0m";

#define CHECK(cond) \
	do { \
		if (!(cond)) { \
			std::cerr << "\n[FAIL] " << __FILE__ << ":" << __LINE__ \
			          << " (" << __func__ << "): " #cond << "\n"; \
			std::exit(1); \
		} \
	} while (0)

struct ConstantHasher {
	size_t operator()(int) const noexcept {
		return 42;
	}
};

struct ThrowOnCopy {
	int value = 0;
	static int copiesLeft;
	static int active;

	ThrowOnCopy() noexcept { active++; }
	explicit ThrowOnCopy(int v) noexcept : value(v) { active++; }
	~ThrowOnCopy() noexcept { active--; }

	ThrowOnCopy(const ThrowOnCopy& other) : value(other.value) {
		if (copiesLeft >= 0) {
			if (copiesLeft == 0) {
				throw std::runtime_error("Simulated copy failure");
			}
			copiesLeft--;
		}
		active++;
	}

	ThrowOnCopy(ThrowOnCopy&& other) noexcept : value(other.value) {
		other.value = 0;
		active++;
	}

	ThrowOnCopy& operator=(const ThrowOnCopy& other) {
		if (this != &other) {
			if (copiesLeft >= 0) {
				if (copiesLeft == 0) {
					throw std::runtime_error("Simulated copy-assign failure");
				}
				copiesLeft--;
			}
			value = other.value;
		}
		return *this;
	}

	ThrowOnCopy& operator=(ThrowOnCopy&& other) noexcept {
		if (this != &other) {
			value = other.value;
			other.value = 0;
		}
		return *this;
	}

	bool operator<(const ThrowOnCopy& other) const noexcept { return value < other.value; }
	bool operator==(const ThrowOnCopy& other) const noexcept { return value == other.value; }
};

int ThrowOnCopy::copiesLeft = -1;
int ThrowOnCopy::active = 0;

static void printSection(const char* title) {
	std::cout << "\n" << title << "\n";
}

static void printOk(const char* name) {
	std::cout << GREEN << "  [OK] " << name << RESET << "\n";
}

static void testUnqPtrSingle() {
	UnqPtr<int> empty;
	CHECK(!empty);
	CHECK(empty.get() == nullptr);
	CHECK(empty.release() == nullptr);
	empty.reset();

	UnqPtr<int> p1(new int(42));
	CHECK(bool(p1));
	CHECK(*p1 == 42);
	*p1 = 43;
	CHECK(*p1 == 43);

	UnqPtr<int> p2(std::move(p1));
	CHECK(!p1);
	CHECK(bool(p2));
	CHECK(*p2 == 43);

	auto& self = p2;
	p2 = std::move(self);
	CHECK(bool(p2));
	CHECK(*p2 == 43);

	int* raw = p2.release();
	CHECK(!p2);
	CHECK(raw != nullptr && *raw == 43);
	delete raw;

	MemoryTracker::resetCount();
	{
		UnqPtr<MemoryTracker> a(new MemoryTracker(10));
		UnqPtr<MemoryTracker> b(new MemoryTracker(20));
		CHECK(MemoryTracker::getActiveCount() == 2);
		CHECK(a->getValue() == 10);

		a = std::move(b);
		CHECK(MemoryTracker::getActiveCount() == 1);
		CHECK(!b);
		CHECK(a->getValue() == 20);

		a.reset(a.get());
		CHECK(MemoryTracker::getActiveCount() == 1);

		a.reset(new MemoryTracker(30));
		CHECK(MemoryTracker::getActiveCount() == 1);
		CHECK(a->getValue() == 30);

		UnqPtr<MemoryTracker> emptyObj;
		a = std::move(emptyObj);
		CHECK(MemoryTracker::getActiveCount() == 0);
		CHECK(!a);
	}
	CHECK(MemoryTracker::getActiveCount() == 0);

	printOk("UnqPtr<T>: владение, move, reset, release и утечки");
}

static void testUnqPtrArray() {
	UnqPtr<int[]> empty;
	CHECK(!empty);
	CHECK(empty.release() == nullptr);
	empty.reset();

	UnqPtr<int[]> arr(new int[4]);
	for (size_t i = 0; i < 4; i++) {
		arr[i] = static_cast<int>((i + 1) * 10);
	}
	CHECK(arr[0] == 10);
	CHECK(arr[3] == 40);

	UnqPtr<int[]> moved(std::move(arr));
	CHECK(!arr);
	CHECK(moved[2] == 30);

	auto& self = moved;
	moved = std::move(self);
	CHECK(moved[1] == 20);

	int* raw = moved.release();
	CHECK(!moved);
	CHECK(raw[0] == 10 && raw[3] == 40);
	delete[] raw;

	MemoryTracker::resetCount();
	{
		UnqPtr<MemoryTracker[]> a(new MemoryTracker[5]);
		UnqPtr<MemoryTracker[]> b(new MemoryTracker[2]);
		CHECK(MemoryTracker::getActiveCount() == 7);

		a = std::move(b);
		CHECK(MemoryTracker::getActiveCount() == 2);
		CHECK(!b);

		a.reset(a.get());
		CHECK(MemoryTracker::getActiveCount() == 2);

		a.reset(new MemoryTracker[3]);
		CHECK(MemoryTracker::getActiveCount() == 3);

		a.reset();
		CHECK(MemoryTracker::getActiveCount() == 0);
	}
	CHECK(MemoryTracker::getActiveCount() == 0);

	printOk("UnqPtr<T[]>: массивы, operator[], move и delete[]");
}

static void testDynamicArrayOps() {
	DynamicArray<int> empty;
	CHECK(empty.isEmpty());
	CHECK(empty.getSize() == 0);

	bool caught = false;
	try { empty.popBack(); } catch (const std::out_of_range&) { caught = true; }
	CHECK(caught);

	caught = false;
	try { empty.at(0); } catch (const std::out_of_range&) { caught = true; }
	CHECK(caught);

	caught = false;
	try { empty.removeAt(0); } catch (const std::out_of_range&) { caught = true; }
	CHECK(caught);

	caught = false;
	try { empty.insertAt(1, 5); } catch (const std::out_of_range&) { caught = true; }
	CHECK(caught);

	DynamicArray<int> zeroCap(0);
	zeroCap.pushBack(10);
	zeroCap.pushBack(20);
	CHECK(zeroCap.getSize() == 2);
	CHECK(zeroCap[0] == 10 && zeroCap[1] == 20);

	DynamicArray<int> arr;
	for (int i = 0; i < 20; i++) {
		arr.pushBack(i * 2);
	}
	const DynamicArray<int>& constArr = arr;
	CHECK(constArr.getSize() == 20);
	CHECK(constArr.at(5) == 10);

	caught = false;
	try { (void)constArr.at(20); } catch (const std::out_of_range&) { caught = true; }
	CHECK(caught);

	arr.insertAt(0, 999);
	arr.insertAt(10, 555);
	arr.insertAt(arr.getSize(), 777);
	CHECK(arr.getSize() == 23);
	CHECK(arr[0] == 999 && arr[10] == 555 && arr[22] == 777);

	arr.removeAt(0);
	arr.removeAt(arr.getSize() - 1);
	arr.popBack();
	CHECK(arr.getSize() == 20);
	CHECK(arr[0] == 0);

	MemoryTracker::resetCount();
	{
		DynamicArray<MemoryTracker> tracked;
		for (int i = 0; i < 25; i++) {
			tracked.pushBack(MemoryTracker(i));
		}
		tracked.insertAt(0, MemoryTracker(100));
		tracked.removeAt(0);
		tracked.popBack();
		tracked.clear();
		CHECK(tracked.isEmpty());
	}
	CHECK(MemoryTracker::getActiveCount() == 0);

	printOk("DynamicArray: вставка, удаление, границы и исключения");
}

static void testDynamicArrayCopyMove() {
	DynamicArray<int> arr;
	for (int i = 0; i < 15; i++) {
		arr.pushBack(i + 1);
	}

	DynamicArray<int> copyArr(arr);
	copyArr[0] = -100;
	CHECK(arr[0] == 1);
	CHECK(copyArr[0] == -100);

	auto& selfCopy = copyArr;
	copyArr = selfCopy;
	CHECK(copyArr.getSize() == 15);
	CHECK(copyArr[0] == -100);

	DynamicArray<int> assignArr;
	assignArr = copyArr;
	assignArr[1] = -200;
	CHECK(copyArr[1] == 2);
	CHECK(assignArr[1] == -200);

	DynamicArray<int> movedArr(std::move(assignArr));
	CHECK(movedArr.getSize() == 15);
	CHECK(assignArr.isEmpty());

	assignArr.pushBack(55);
	CHECK(assignArr.getSize() == 1 && assignArr[0] == 55);

	auto& selfMove = movedArr;
	movedArr = std::move(selfMove);
	CHECK(movedArr.getSize() == 15);

	DynamicArray<int> moveAssign;
	moveAssign = std::move(movedArr);
	CHECK(moveAssign.getSize() == 15);
	CHECK(movedArr.isEmpty());

	printOk("DynamicArray: копирование, перемещение и самоприсваивание");
}

static void testPersonModels() {
	PersonID id1(1000, 10);
	PersonID id1Copy(1000, 10);
	PersonID id2(1000, 20);
	PersonID id3(2000, 1);

	CHECK(id1 == id1Copy);
	CHECK(!(id1 != id1Copy));
	CHECK(!(id1 < id1Copy));
	CHECK(id1 != id2);
	CHECK(id1 < id2);
	CHECK(!(id2 < id1));
	CHECK(id2 < id3);

	std::ostringstream ossId;
	ossId << id1;
	CHECK(ossId.str() == "[1000-10]");

	Student s1(id1, "Oleg", "Morozov", 4.8);
	Student sSame(id1, "Boris", "Volkov", 3.1);
	Student sHigh(id2, "Oleg", "Morozov", 4.8);
	CHECK(s1.getID() == id1);
	CHECK(s1.getFirstName() == "Oleg");
	CHECK(s1.getLastName() == "Morozov");
	CHECK(s1.getGPA() == 4.8);
	CHECK(s1 == sSame);
	CHECK(s1 != sHigh);
	CHECK(s1 < sHigh);

	Teacher t1(id3, "Victor", "Gromov", "Math");
	Teacher tLow(id2, "Fedor", "Zhukov", "Physics");
	CHECK(t1.getID() == id3);
	CHECK(t1.getFirstName() == "Victor");
	CHECK(t1.getLastName() == "Gromov");
	CHECK(t1.getDepartment() == "Math");
	CHECK(tLow < t1);
	CHECK(t1 != tLow);

	std::ostringstream ossS;
	ossS << s1;
	CHECK(ossS.str().find("[1000-10]") != std::string::npos);
	CHECK(ossS.str().find("Morozov") != std::string::npos);

	std::ostringstream ossT;
	ossT << t1;
	CHECK(ossT.str().find("[2000-1]") != std::string::npos);
	CHECK(ossT.str().find("Math") != std::string::npos);

	SortedSequence<Teacher> teachers;
	teachers.add(t1);
	teachers.add(tLow);
	CHECK(teachers.getFirst().getID() == id2);
	CHECK(teachers.getLast().getID() == id3);

	HashTableChaining<PersonID, Teacher> teacherHash;
	SortedSeqDictionary<PersonID, Teacher> teacherSorted(SearchMode::FIBONACCI);
	teacherHash.add(t1.getID(), t1);
	teacherHash.add(tLow.getID(), tLow);
	teacherSorted.add(t1.getID(), t1);
	teacherSorted.add(tLow.getID(), tLow);
	CHECK(teacherHash.get(id3).getDepartment() == "Math");
	CHECK(teacherSorted.get(id2).getDepartment() == "Physics");

	printOk("PersonID, Student, Teacher: сравнение, вывод и работа в структурах");
}

static void testPairAndHasher() {
	Pair<int, int> pZero;
	Pair<int, int> pEq(0, 0);
	Pair<int, int> pDiffVal(0, 1);
	Pair<int, int> pDiffKey(1, 0);
	CHECK(pZero.key == 0 && pZero.value == 0);
	CHECK(pZero == pEq);
	CHECK(!(pZero == pDiffVal));
	CHECK(!(pZero == pDiffKey));

	std::string text = "moved";
	Pair<int, std::string> pMove(5, std::move(text));
	CHECK(pMove.key == 5);
	CHECK(pMove.value == "moved");

	Hasher<int> intHash;
	CHECK(intHash(123) == intHash(123));
	CHECK(intHash(123) != intHash(124));

	Hasher<std::string> strHash;
	CHECK(strHash("Morozov") == strHash("Morozov"));
	CHECK(strHash("Morozov") != strHash("Volkov"));
	CHECK(strHash("ab") != strHash("ba"));

	Hasher<PersonID> idHash;
	CHECK(idHash(PersonID(4501, 10)) == idHash(PersonID(4501, 10)));
	CHECK(idHash(PersonID(4501, 10)) != idHash(PersonID(4501, 11)));
	CHECK(idHash(PersonID(1, 2)) != idHash(PersonID(2, 1)));
	CHECK(idHash(PersonID(1000, 32)) != idHash(PersonID(1001, 1)));

	printOk("Pair и Hasher: равенство пар, move и качество хеша PersonID");
}

static void testHashTableOps() {
	HashTableChaining<int, int> smallCap(0);
	HashTableChaining<int, int> bigCap(64);
	CHECK(smallCap.getCapacity() == 16);
	CHECK(bigCap.getCapacity() == 64);

	HashTableChaining<int, std::string> ht;
	CHECK(ht.getCount() == 0);
	CHECK(!ht.containsKey(1));
	CHECK(ht.getLoadFactor() == 0.0);

	bool caught = false;
	try { (void)ht.get(1); } catch (const std::out_of_range&) { caught = true; }
	CHECK(caught);

	caught = false;
	try { ht.remove(1); } catch (const std::out_of_range&) { caught = true; }
	CHECK(caught);

	for (int i = 0; i < 40; i++) {
		int key = i;
		std::string val = "val_" + std::to_string(i);
		if (i % 2 == 0) {
			ht.add(key, val);
		} else {
			ht.add(std::move(key), std::move(val));
		}
	}
	CHECK(ht.getCount() == 40);
	CHECK(ht.getLoadFactor() > 0.0);
	CHECK(ht.getLoadFactor() <= 0.75);

	ht.add(10, std::string("updated"));
	CHECK(ht.getCount() == 40);
	CHECK(ht.get(10) == "updated");

	ht.get(10) = "mutated";
	const HashTableChaining<int, std::string>& constHt = ht;
	CHECK(constHt.get(10) == "mutated");

	caught = false;
	try { (void)constHt.get(9999); } catch (const std::out_of_range&) { caught = true; }
	CHECK(caught);

	ht.remove(10);
	CHECK(ht.getCount() == 39);
	CHECK(!ht.containsKey(10));

	ht.clear();
	CHECK(ht.getCount() == 0);
	CHECK(ht.getCapacity() == 16);

	ht.add(99, std::string("ok"));
	CHECK(ht.getCount() == 1 && ht.get(99) == "ok");

	printOk("HashTable: add/get/remove, перезапись ключа и clear");
}

static void testHashTableCollisions() {
	HashTableChaining<int, int, ConstantHasher> ht;
	for (int i = 0; i < 40; i++) {
		ht.add(i, i * 100);
	}
	CHECK(ht.getCount() == 40);
	CHECK(ht.getCapacity() > 16);

	CHECK(!ht.containsKey(999));
	bool caught = false;
	try { (void)ht.get(999); } catch (const std::out_of_range&) { caught = true; }
	CHECK(caught);

	caught = false;
	try { ht.remove(999); } catch (const std::out_of_range&) { caught = true; }
	CHECK(caught);

	ht.add(0, 1111);
	ht.add(20, 7777);
	ht.add(39, 9999);
	CHECK(ht.getCount() == 40);
	CHECK(ht.get(20) == 7777);

	ht.remove(0);
	ht.remove(20);
	ht.remove(39);
	CHECK(ht.getCount() == 37);
	CHECK(!ht.containsKey(0) && !ht.containsKey(20) && !ht.containsKey(39));

	for (int i = 1; i < 39; i++) {
		if (i == 20) continue;
		CHECK(ht.containsKey(i));
		CHECK(ht.get(i) == i * 100);
	}

	printOk("HashTable: 100% коллизии в одной корзине (ConstantHasher)");
}

static void testHashTableRehash() {
	HashTableChaining<int, int> ht;
	CHECK(ht.getCapacity() == 16);

	for (int i = 0; i < 12; i++) {
		ht.add(i * 16, i * 10);
	}
	CHECK(ht.getCount() == 12);
	CHECK(ht.getCapacity() == 16);

	ht.add(0, 555);
	CHECK(ht.getCount() == 12);
	CHECK(ht.getCapacity() == 16);
	CHECK(ht.get(0) == 555);

	ht.add(12 * 16, 120);
	CHECK(ht.getCount() == 13);
	CHECK(ht.getCapacity() == 32);

	ht.remove(12 * 16);
	CHECK(ht.getCount() == 12);
	CHECK(ht.getCapacity() == 32);

	for (int i = 6; i < 12; i++) {
		ht.remove(i * 16);
	}
	CHECK(ht.getCount() == 6);
	CHECK(ht.getCapacity() == 16);

	for (int i = 0; i < 6; i++) {
		ht.remove(i * 16);
	}
	CHECK(ht.getCount() == 0);
	CHECK(ht.getCapacity() == 16);

	printOk("HashTable: пороги 0.75/0.20, rehash и защита от дерганий");
}

static void testHashTableIteratorAndCopy() {
	HashTableChaining<int, int> emptyHt;
	auto emptyIt = emptyHt.getIterator();
	Pair<int, int> dummy;
	CHECK(!emptyIt->hasNext());
	CHECK(!emptyIt->next());
	CHECK(!emptyIt->tryGetCurrentItem(dummy));

	bool caught = false;
	try { (void)emptyIt->getCurrentItem(); } catch (const std::out_of_range&) { caught = true; }
	CHECK(caught);

	HashTableChaining<int, int> ht;
	for (int i = 1; i <= 50; i++) {
		ht.add(i, i * 2);
	}

	auto it = ht.getIterator();
	caught = false;
	try { (void)it->getCurrentItem(); } catch (const std::out_of_range&) { caught = true; }
	CHECK(caught);

	int sum = 0;
	size_t visited = 0;
	while (it->hasNext()) {
		CHECK(it->next());
		Pair<int, int> p;
		CHECK(it->tryGetCurrentItem(p));
		CHECK(it->getCurrentItem().key == p.key);
		sum += p.key;
		visited++;
	}
	CHECK(visited == 50);
	CHECK(sum == 50 * 51 / 2);
	CHECK(!it->next());

	caught = false;
	try { (void)it->getCurrentItem(); } catch (const std::out_of_range&) { caught = true; }
	CHECK(caught);

	HashTableChaining<int, int> copyHt(ht);
	copyHt.add(1, 9999);
	CHECK(ht.get(1) == 2);
	CHECK(copyHt.get(1) == 9999);

	auto& selfCopy = copyHt;
	copyHt = selfCopy;
	CHECK(copyHt.getCount() == 50);

	HashTableChaining<int, int> copyAssign;
	copyAssign.add(777, 1);
	copyAssign = copyHt;
	copyAssign.add(2, 8888);
	CHECK(copyAssign.getCount() == 50);
	CHECK(copyHt.get(2) == 4);
	CHECK(copyAssign.get(2) == 8888);

	HashTableChaining<int, int> movedHt(std::move(copyHt));
	CHECK(movedHt.getCount() == 50);
	CHECK(copyHt.getCount() == 0);
	CHECK(copyHt.getCapacity() == 0);
	CHECK(copyHt.getLoadFactor() == 0.0);
	CHECK(!copyHt.containsKey(1));

	caught = false;
	try { (void)copyHt.get(1); } catch (const std::out_of_range&) { caught = true; }
	CHECK(caught);

	copyHt.add(7, 77);
	CHECK(copyHt.getCount() == 1);
	CHECK(copyHt.getCapacity() == 16);
	CHECK(copyHt.get(7) == 77);

	auto& selfMove = movedHt;
	movedHt = std::move(selfMove);
	CHECK(movedHt.getCount() == 50);

	HashTableChaining<int, int> moveAssign;
	moveAssign = std::move(movedHt);
	CHECK(moveAssign.getCount() == 50);
	CHECK(movedHt.getCount() == 0);

	printOk("HashTable: итератор, Rule of Five и состояние после move");
}

static void testSortedSequenceOps() {
	SortedSequence<int> seq;
	CHECK(seq.getIsEmpty());
	CHECK(seq.getLength() == 0);
	CHECK(seq.indexOf(10) == -1);
	CHECK(seq.lowerBound(10) == 0);
	CHECK(!seq.remove(10));

	bool caught = false;
	try { (void)seq.getFirst(); } catch (const std::out_of_range&) { caught = true; }
	CHECK(caught);

	caught = false;
	try { (void)seq.getLast(); } catch (const std::out_of_range&) { caught = true; }
	CHECK(caught);

	caught = false;
	try { (void)seq.get(0); } catch (const std::out_of_range&) { caught = true; }
	CHECK(caught);

	caught = false;
	try { (void)seq.getSubsequence(0, 0); } catch (const std::out_of_range&) { caught = true; }
	CHECK(caught);

	for (int i = 20; i >= 1; i--) {
		seq.add(i);
	}
	CHECK(seq.getLength() == 20);
	CHECK(seq.getFirst() == 1 && seq.getLast() == 20);
	for (size_t i = 0; i < 20; i++) {
		CHECK(seq.get(i) == static_cast<int>(i + 1));
	}

	auto sub = seq.getSubsequence(4, 9);
	CHECK(sub->getLength() == 6);
	CHECK(sub->getFirst() == 5 && sub->getLast() == 10);

	auto singleSub = seq.getSubsequence(7, 7);
	CHECK(singleSub->getLength() == 1 && singleSub->getFirst() == 8);

	caught = false;
	try { (void)seq.getSubsequence(8, 3); } catch (const std::out_of_range&) { caught = true; }
	CHECK(caught);

	caught = false;
	try { (void)seq.getSubsequence(0, 20); } catch (const std::out_of_range&) { caught = true; }
	CHECK(caught);

	seq.clear();
	seq.add(10);
	seq.add(5);
	seq.add(10);
	seq.add(1);
	seq.add(5);
	CHECK(seq.get(0) == 1 && seq.get(1) == 5 && seq.get(2) == 5);
	CHECK(seq.get(3) == 10 && seq.get(4) == 10);
	CHECK(seq.lowerBound(5) == 1);
	CHECK(seq.lowerBound(10) == 3);
	CHECK(seq.remove(5));
	CHECK(seq.getLength() == 4);
	CHECK(seq.indexOf(5) >= 0);

	printOk("SortedSequence: порядок, дубликаты, lowerBound и подпоследовательность");
}

static void checkSearchMode(SearchMode mode, size_t p, size_t q) {
	const size_t sizes[] = { 0, 1, 2, 3, 5, 8, 13, 21, 65 };
	for (size_t s = 0; s < 9; s++) {
		size_t n = sizes[s];
		SortedSequence<int> seq(mode, p, q);
		for (size_t i = 0; i < n; i++) {
			seq.add(static_cast<int>(((i * 19) % n) * 2));
		}
		CHECK(seq.getLength() == n);
		CHECK(seq.indexOf(-2) == -1);
		CHECK(seq.lowerBound(-2) == 0);
		CHECK(seq.indexOf(static_cast<int>(n * 2)) == -1);
		CHECK(seq.lowerBound(static_cast<int>(n * 2)) == n);

		for (size_t i = 0; i < n; i++) {
			int present = static_cast<int>(i * 2);
			int missing = present + 1;
			CHECK(seq.indexOf(present) == static_cast<int>(i));
			CHECK(seq.lowerBound(present) == i);
			CHECK(seq.indexOf(missing) == -1);
			CHECK(seq.lowerBound(missing) == i + 1);
		}
	}

	SortedSequence<int> dups(mode, p, q);
	const int vals[] = { 5, 1, 5, 3, 1, 5, 8, 3, 3, 8, 1 };
	for (int v : vals) {
		dups.add(v);
	}
	CHECK(dups.getLength() == 11);
	CHECK(dups.lowerBound(0) == 0);
	CHECK(dups.lowerBound(1) == 0);
	CHECK(dups.lowerBound(2) == 3);
	CHECK(dups.lowerBound(3) == 3);
	CHECK(dups.lowerBound(5) == 6);
	CHECK(dups.lowerBound(8) == 9);
	CHECK(dups.lowerBound(9) == 11);

	int idx3 = dups.indexOf(3);
	CHECK(idx3 >= 3 && idx3 <= 5 && dups.get(static_cast<size_t>(idx3)) == 3);
	int idx5 = dups.indexOf(5);
	CHECK(idx5 >= 6 && idx5 <= 8 && dups.get(static_cast<size_t>(idx5)) == 5);
	CHECK(dups.indexOf(4) == -1);
}

static void testSortedSequenceModes() {
	checkSearchMode(SearchMode::HALF, 1, 1);
	checkSearchMode(SearchMode::GOLDEN_RATIO, 1, 1);
	checkSearchMode(SearchMode::FIBONACCI, 1, 1);
	checkSearchMode(SearchMode::RATIO, 1, 3);
	checkSearchMode(SearchMode::RATIO, 3, 1);
	checkSearchMode(SearchMode::RATIO, 1, 100);
	checkSearchMode(SearchMode::RATIO, 100, 1);

	bool caught = false;
	try { SortedSequence<int>(SearchMode::RATIO, 0, 3); } catch (const std::invalid_argument&) { caught = true; }
	CHECK(caught);

	caught = false;
	try { SortedSequence<int>(SearchMode::RATIO, 3, 0); } catch (const std::invalid_argument&) { caught = true; }
	CHECK(caught);

	SortedSequence<int> seq;
	caught = false;
	try { seq.setSearchMode(SearchMode::RATIO, 0, 5); } catch (const std::invalid_argument&) { caught = true; }
	CHECK(caught);

	printOk("SortedSequence: 4 режима поиска + дубликаты (1/2, золотое, Фибоначчи, p:q)");
}

static void testSortedSequenceIteratorAndCopy() {
	SortedSequence<int> seq;
	for (int i = 10; i >= 1; i--) {
		seq.add(i);
	}
	CHECK(seq.remove(5));
	CHECK(!seq.remove(5));
	seq.removeAt(0);
	seq.removeAt(seq.getLength() - 1);
	CHECK(seq.getLength() == 7);
	CHECK(seq.getFirst() == 2 && seq.getLast() == 9);

	bool caught = false;
	try { seq.removeAt(7); } catch (const std::out_of_range&) { caught = true; }
	CHECK(caught);

	auto it = seq.getIterator();
	caught = false;
	try { (void)it->getCurrentItem(); } catch (const std::out_of_range&) { caught = true; }
	CHECK(caught);

	int prev = -1;
	size_t count = 0;
	while (it->next()) {
		int cur = it->getCurrentItem();
		int tmp = 0;
		CHECK(it->tryGetCurrentItem(tmp));
		CHECK(tmp == cur);
		CHECK(cur > prev);
		prev = cur;
		count++;
	}
	CHECK(count == 7);
	CHECK(!it->hasNext());

	SortedSequence<int> copySeq(seq);
	copySeq.add(100);
	CHECK(seq.getLast() == 9);
	CHECK(copySeq.getLast() == 100);

	auto& selfCopy = copySeq;
	copySeq = selfCopy;
	CHECK(copySeq.getLast() == 100);

	SortedSequence<int> assignSeq;
	assignSeq = copySeq;
	assignSeq.add(200);
	CHECK(copySeq.getLast() == 100);
	CHECK(assignSeq.getLast() == 200);

	SortedSequence<int> moveSeq(std::move(assignSeq));
	CHECK(moveSeq.getLast() == 200);
	CHECK(assignSeq.getIsEmpty());

	assignSeq.add(77);
	CHECK(assignSeq.getLength() == 1 && assignSeq.getFirst() == 77);

	auto& selfMove = moveSeq;
	moveSeq = std::move(selfMove);
	CHECK(moveSeq.getLast() == 200);

	SortedSequence<int> moveAssign;
	moveAssign = std::move(moveSeq);
	CHECK(moveAssign.getLast() == 200);
	CHECK(moveSeq.getIsEmpty());

	printOk("SortedSequence: удаление, итератор и полный Rule of Five");
}

static void checkDictionary(IDictionary<int, std::string>& dict) {
	CHECK(dict.getCount() == 0);
	CHECK(!dict.containsKey(1));

	bool caught = false;
	try { (void)dict.get(1); } catch (const std::out_of_range&) { caught = true; }
	CHECK(caught);

	caught = false;
	try { dict.remove(1); } catch (const std::out_of_range&) { caught = true; }
	CHECK(caught);

	for (int i = 0; i < 60; i++) {
		int key = (i * 23) % 60;
		std::string val = "item_" + std::to_string(key);
		if (i % 2 == 0) {
			dict.add(key, val);
		} else {
			dict.add(std::move(key), std::move(val));
		}
	}
	CHECK(dict.getCount() == 60);

	for (int i = 0; i < 60; i++) {
		CHECK(dict.containsKey(i));
		CHECK(dict.get(i) == "item_" + std::to_string(i));
	}

	dict.add(0, std::string("first_upd"));
	dict.add(59, std::string("last_upd"));
	CHECK(dict.getCount() == 60);
	CHECK(dict.get(0) == "first_upd");
	CHECK(dict.get(59) == "last_upd");

	auto it = dict.getIterator();
	int sum = 0;
	size_t cnt = 0;
	while (it->next()) {
		Pair<int, std::string> p;
		CHECK(it->tryGetCurrentItem(p));
		sum += p.key;
		cnt++;
	}
	CHECK(cnt == 60 && sum == 59 * 60 / 2);

	for (int i = 0; i < 45; i++) {
		dict.remove(i);
	}
	CHECK(dict.getCount() == 15);
	for (int i = 0; i < 60; i++) {
		CHECK(dict.containsKey(i) == (i >= 45));
	}
}

static void testSortedSeqDictionary() {
	SortedSeqDictionary<int, std::string> d1(SearchMode::HALF);
	SortedSeqDictionary<int, std::string> d2(SearchMode::GOLDEN_RATIO);
	SortedSeqDictionary<int, std::string> d3(SearchMode::FIBONACCI);
	SortedSeqDictionary<int, std::string> d4(SearchMode::RATIO, 2, 5);
	checkDictionary(d1);
	checkDictionary(d2);
	checkDictionary(d3);
	checkDictionary(d4);

	auto it = d1.getIterator();
	int prevKey = -1;
	while (it->next()) {
		int k = it->getCurrentItem().key;
		CHECK(k > prevKey);
		prevKey = k;
	}

	d1.get(59) = "mutated";
	const SortedSeqDictionary<int, std::string>& constD1 = d1;
	CHECK(constD1.get(59) == "mutated");

	d1.setSearchMode(SearchMode::FIBONACCI);
	CHECK(d1.getSearchMode() == SearchMode::FIBONACCI);

	SortedSeqDictionary<int, std::string> copyD(d1);
	copyD.add(59, std::string("copy_val"));
	CHECK(d1.get(59) == "mutated");
	CHECK(copyD.get(59) == "copy_val");

	auto& selfCopy = copyD;
	copyD = selfCopy;
	CHECK(copyD.get(59) == "copy_val");

	SortedSeqDictionary<int, std::string> assignD;
	assignD = copyD;
	assignD.add(59, std::string("assigned_val"));
	CHECK(copyD.get(59) == "copy_val");
	CHECK(assignD.get(59) == "assigned_val");

	SortedSeqDictionary<int, std::string> moveD(std::move(assignD));
	CHECK(moveD.get(59) == "assigned_val");
	CHECK(assignD.getCount() == 0);

	assignD.add(7, std::string("revived"));
	CHECK(assignD.getCount() == 1 && assignD.get(7) == "revived");

	auto& selfMove = moveD;
	moveD = std::move(selfMove);
	CHECK(moveD.get(59) == "assigned_val");

	SortedSeqDictionary<int, std::string> moveAssign;
	moveAssign = std::move(moveD);
	CHECK(moveAssign.get(59) == "assigned_val");
	CHECK(moveD.getCount() == 0);

	moveAssign.clear();
	CHECK(moveAssign.getCount() == 0);

	printOk("SortedSeqDictionary: 4 режима, обход по ключам и полный Rule of Five");
}

static void testAliasingSafety() {
	DynamicArray<std::string> arr;
	for (int i = 0; i < 4; i++) {
		arr.pushBack("str_" + std::to_string(i));
	}
	CHECK(arr.getSize() == arr.getCapacity());
	arr.pushBack(arr[0]);
	CHECK(arr.getSize() == 5 && arr[4] == "str_0");

	arr.insertAt(0, arr[0]);
	arr.insertAt(0, arr[arr.getSize() - 1]);
	CHECK(arr[0] == "str_0" && arr[1] == "str_0");

	HashTableChaining<int, std::string> ht;
	for (int i = 0; i < 12; i++) {
		ht.add(i, "val_" + std::to_string(i));
	}
	CHECK(ht.getCapacity() == 16);
	ht.add(100, ht.get(0));
	CHECK(ht.getCapacity() == 32);
	CHECK(ht.get(100) == "val_0");
	CHECK(ht.get(0) == "val_0");

	SortedSequence<std::string> seq;
	seq.add("b");
	seq.add("c");
	seq.add("d");
	seq.add("e");
	seq.add(seq.get(0));
	seq.add(seq.getLast());
	CHECK(seq.getLength() == 6);
	CHECK(seq.getFirst() == "b" && seq.getLast() == "e");

	SortedSeqDictionary<int, std::string> sd;
	for (int i = 0; i < 4; i++) {
		sd.add(i, "sd_" + std::to_string(i));
	}
	sd.add(10, sd.get(0));
	sd.add(-1, sd.get(10));
	CHECK(sd.get(10) == "sd_0" && sd.get(-1) == "sd_0");

	printOk("Самоссылки (aliasing) при reserve/rehash/сдвигах без use-after-free");
}

static void testExceptionSafety() {
	ThrowOnCopy::active = 0;
	ThrowOnCopy::copiesLeft = -1;
	{
		DynamicArray<ThrowOnCopy> a;
		DynamicArray<ThrowOnCopy> b;
		for (int i = 0; i < 5; i++) {
			a.pushBack(ThrowOnCopy(i + 1));
			b.pushBack(ThrowOnCopy((i + 1) * 10));
		}
		ThrowOnCopy::copiesLeft = 2;
		bool caught = false;
		try {
			a = b;
		} catch (const std::runtime_error&) {
			caught = true;
		}
		ThrowOnCopy::copiesLeft = -1;
		CHECK(caught);
		CHECK(a.getSize() == 5 && a[0].value == 1 && a[4].value == 5);

		HashTableChaining<int, ThrowOnCopy> h1;
		HashTableChaining<int, ThrowOnCopy> h2;
		for (int i = 0; i < 6; i++) {
			h1.add(i, ThrowOnCopy(i));
			h2.add(i + 100, ThrowOnCopy(i + 100));
		}
		ThrowOnCopy::copiesLeft = 2;
		caught = false;
		try {
			h1 = h2;
		} catch (const std::runtime_error&) {
			caught = true;
		}
		ThrowOnCopy::copiesLeft = -1;
		CHECK(caught);
		CHECK(h1.getCount() == 6 && h1.get(0).value == 0 && !h1.containsKey(100));

		SortedSeqDictionary<int, ThrowOnCopy> s1;
		SortedSeqDictionary<int, ThrowOnCopy> s2;
		for (int i = 0; i < 6; i++) {
			s1.add(i, ThrowOnCopy(i));
			s2.add(i + 100, ThrowOnCopy(i + 100));
		}
		ThrowOnCopy::copiesLeft = 2;
		caught = false;
		try {
			s1 = s2;
		} catch (const std::runtime_error&) {
			caught = true;
		}
		ThrowOnCopy::copiesLeft = -1;
		CHECK(caught);
		CHECK(s1.getCount() == 6 && s1.get(0).value == 0 && !s1.containsKey(100));
	}
	CHECK(ThrowOnCopy::active == 0);

	printOk("Безопасность при исключениях (copy-and-swap, отсутствие утечек)");
}

static void testPolymorphismAndIndexing() {
	HashTableChaining<int, std::string> ht;
	SortedSeqDictionary<int, std::string> sd(SearchMode::GOLDEN_RATIO);
	IDictionary<int, std::string>* dicts[2] = { &ht, &sd };
	checkDictionary(*dicts[0]);
	checkDictionary(*dicts[1]);

	SortedSequence<int> seq;
	ISortedSequence<int>* seqBase = &seq;
	seqBase->add(30);
	seqBase->add(10);
	seqBase->add(20);
	CHECK(seqBase->getLength() == 3);
	CHECK(seqBase->getFirst() == 10 && seqBase->getLast() == 30);

	MemoryTracker::resetCount();
	{
		UnqPtr<IDictionary<int, MemoryTracker>> polyHt(new HashTableChaining<int, MemoryTracker>());
		UnqPtr<IDictionary<int, MemoryTracker>> polySd(new SortedSeqDictionary<int, MemoryTracker>(SearchMode::FIBONACCI));
		UnqPtr<ISortedSequence<MemoryTracker>> polySeq(new SortedSequence<MemoryTracker>(SearchMode::GOLDEN_RATIO));
		for (int i = 0; i < 30; i++) {
			polyHt->add(i, MemoryTracker(i));
			polySd->add(i, MemoryTracker(i));
			polySeq->add(MemoryTracker(30 - i));
		}
		CHECK(MemoryTracker::getActiveCount() >= 90);
	}
	CHECK(MemoryTracker::getActiveCount() == 0);

	DynamicArray<Student> students;
	students.pushBack(Student(PersonID(4501, 100), "Oleg", "Morozov", 4.5));
	students.pushBack(Student(PersonID(4502, 200), "Boris", "Volkov", 3.9));
	students.pushBack(Student(PersonID(4501, 105), "Pavel", "Morozov", 4.8));

	HashTableChaining<PersonID, size_t> hashId;
	SortedSeqDictionary<PersonID, size_t> sortedId(SearchMode::FIBONACCI);
	HashTableChaining<std::string, DynamicArray<size_t>> hashName;
	SortedSeqDictionary<std::string, DynamicArray<size_t>> sortedName(SearchMode::GOLDEN_RATIO);

	for (size_t i = 0; i < students.getSize(); i++) {
		hashId.add(students[i].getID(), i);
		sortedId.add(students[i].getID(), i);

		std::string ln = students[i].getLastName();
		if (hashName.containsKey(ln)) {
			hashName.get(ln).pushBack(i);
		} else {
			DynamicArray<size_t> list;
			list.pushBack(i);
			hashName.add(ln, list);
		}
		if (sortedName.containsKey(ln)) {
			sortedName.get(ln).pushBack(i);
		} else {
			DynamicArray<size_t> list;
			list.pushBack(i);
			sortedName.add(ln, list);
		}
	}

	CHECK(hashId.get(PersonID(4501, 105)) == 2);
	CHECK(sortedId.get(PersonID(4501, 105)) == 2);
	CHECK(!hashId.containsKey(PersonID(9999, 1)));
	CHECK(hashName.get("Morozov").getSize() == 2);
	CHECK(sortedName.get("Morozov").getSize() == 2);

	printOk("Полиморфизм (IDictionary/ISortedSequence) и индексирование Person");
}

static void testStressAndLeaks() {
	MemoryTracker::resetCount();
	{
		HashTableChaining<int, MemoryTracker> ht;
		SortedSeqDictionary<int, MemoryTracker> sd(SearchMode::FIBONACCI);
		SortedSequence<MemoryTracker> seq(SearchMode::GOLDEN_RATIO);

		for (int i = 0; i < 1000; i++) {
			int key = (i * 37) % 1000;
			ht.add(key, MemoryTracker(key));
			sd.add(key, MemoryTracker(key));
			seq.add(MemoryTracker(key));
		}
		CHECK(ht.getCount() == 1000 && sd.getCount() == 1000 && seq.getLength() == 1000);
		CHECK(ht.getLoadFactor() <= 0.75);

		for (size_t i = 1; i < seq.getLength(); i++) {
			CHECK(!(seq.get(i) < seq.get(i - 1)));
		}

		for (int i = 0; i < 1000; i++) {
			CHECK(ht.containsKey(i) && sd.containsKey(i));
			CHECK(ht.get(i).getValue() == i && sd.get(i).getValue() == i);
			CHECK(seq.indexOf(MemoryTracker(i)) == i);
		}

		for (int i = 0; i < 800; i++) {
			ht.remove(i);
			sd.remove(i);
		}
		CHECK(ht.getCount() == 200 && sd.getCount() == 200);
		CHECK(ht.getLoadFactor() <= 0.75);

		auto it = sd.getIterator();
		int prevKey = -1;
		size_t visited = 0;
		while (it->next()) {
			Pair<int, MemoryTracker> p = it->getCurrentItem();
			CHECK(p.key > prevKey);
			CHECK(ht.containsKey(p.key));
			CHECK(ht.get(p.key).getValue() == p.value.getValue());
			prevKey = p.key;
			visited++;
		}
		CHECK(visited == 200);

		HashTableChaining<int, MemoryTracker> htCopy(ht);
		HashTableChaining<int, MemoryTracker> htMove(std::move(htCopy));
		SortedSeqDictionary<int, MemoryTracker> sdCopy(sd);
		SortedSeqDictionary<int, MemoryTracker> sdMove(std::move(sdCopy));
		CHECK(htMove.getCount() == 200 && sdMove.getCount() == 200);
	}
	CHECK(MemoryTracker::getActiveCount() == 0);

	printOk("Стресс-тест (1000 элементов), инварианты и контроль утечек MemoryTracker");
}

int runAllTests() {
	std::cout << "\n=== Запуск модульных тестов ===\n";

	printSection("1. Память и базовые контейнеры");
	testUnqPtrSingle();
	testUnqPtrArray();
	testDynamicArrayOps();
	testDynamicArrayCopyMove();

	printSection("2. Предметная область и вспомогательные типы");
	testPersonModels();
	testPairAndHasher();

	printSection("3. Хеш-таблица (HashTableChaining)");
	testHashTableOps();
	testHashTableCollisions();
	testHashTableRehash();
	testHashTableIteratorAndCopy();

	printSection("4. Отсортированная последовательность и словарь");
	testSortedSequenceOps();
	testSortedSequenceModes();
	testSortedSequenceIteratorAndCopy();
	testSortedSeqDictionary();

	printSection("5. Безопасность, интеграция и стресс-тест");
	testAliasingSafety();
	testExceptionSafety();
	testPolymorphismAndIndexing();
	testStressAndLeaks();

	std::cout << "\n" << GREEN << "Все 18 тестов пройдены успешно! Утечек: 0." << RESET << "\n";
	return 0;
}