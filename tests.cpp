#include "tests.hpp"
#include "HashTableChaining.hpp"
#include "SortedSequence.hpp"
#include "Person.hpp"
#include "MemoryTracker.hpp"

#include <cassert>
#include <iostream>
#include <sstream>
#include <stdexcept>


static const char* GREEN = "\033[32m";
static const char* RESET = "\033[0m";

struct ConstantHasher {
	size_t operator()(int) const noexcept {
		return 42;
	}
};

static void printSection(const char* title) {
	std::cout << "\n" << title << "\n";
}

static void printOk(const char* name) {
	std::cout << GREEN << "  [OK] " << name << RESET << "\n";
}

static void testUnqPtrSingle() {
	UnqPtr<int> empty;
	assert(!empty);
	assert(empty.get() == nullptr);
	assert(empty.release() == nullptr);
	empty.reset();

	UnqPtr<int> p1(new int(42));
	assert(bool(p1));
	assert(*p1 == 42);
	*p1 = 43;
	assert(*p1 == 43);

	UnqPtr<int> p2(std::move(p1));
	assert(!p1);
	assert(bool(p2));
	assert(*p2 == 43);

	auto& self = p2;
	p2 = std::move(self);
	assert(bool(p2));
	assert(*p2 == 43);

	int* raw = p2.release();
	assert(!p2);
	assert(raw != nullptr && *raw == 43);
	delete raw;

	MemoryTracker::resetCount();
	{
		UnqPtr<MemoryTracker> a(new MemoryTracker(10));
		UnqPtr<MemoryTracker> b(new MemoryTracker(20));
		assert(MemoryTracker::getActiveCount() == 2);
		assert(a->getValue() == 10);

		a = std::move(b);
		assert(MemoryTracker::getActiveCount() == 1);
		assert(!b);
		assert(a->getValue() == 20);

		a.reset(a.get());
		assert(MemoryTracker::getActiveCount() == 1);

		a.reset(new MemoryTracker(30));
		assert(MemoryTracker::getActiveCount() == 1);
		assert(a->getValue() == 30);

		UnqPtr<MemoryTracker> emptyObj;
		a = std::move(emptyObj);
		assert(MemoryTracker::getActiveCount() == 0);
		assert(!a);
	}
	assert(MemoryTracker::getActiveCount() == 0);

	printOk("UnqPtr<T>: владение, move, reset, release и утечки");
}

static void testUnqPtrArray() {
	UnqPtr<int[]> empty;
	assert(!empty);
	assert(empty.release() == nullptr);
	empty.reset();

	UnqPtr<int[]> arr(new int[4]);
	for (size_t i = 0; i < 4; i++) {
		arr[i] = static_cast<int>((i + 1) * 10);
	}
	assert(arr[0] == 10);
	assert(arr[3] == 40);

	UnqPtr<int[]> moved(std::move(arr));
	assert(!arr);
	assert(moved[2] == 30);

	auto& self = moved;
	moved = std::move(self);
	assert(moved[1] == 20);

	int* raw = moved.release();
	assert(!moved);
	assert(raw[0] == 10 && raw[3] == 40);
	delete[] raw;

	MemoryTracker::resetCount();
	{
		UnqPtr<MemoryTracker[]> a(new MemoryTracker[5]);
		UnqPtr<MemoryTracker[]> b(new MemoryTracker[2]);
		assert(MemoryTracker::getActiveCount() == 7);

		a = std::move(b);
		assert(MemoryTracker::getActiveCount() == 2);
		assert(!b);

		a.reset(a.get());
		assert(MemoryTracker::getActiveCount() == 2);

		a.reset(new MemoryTracker[3]);
		assert(MemoryTracker::getActiveCount() == 3);

		a.reset();
		assert(MemoryTracker::getActiveCount() == 0);
	}
	assert(MemoryTracker::getActiveCount() == 0);

	printOk("UnqPtr<T[]>: массивы, operator[], move и delete[]");
}

static void testDynamicArrayOps() {
	DynamicArray<int> empty;
	assert(empty.isEmpty());
	assert(empty.getSize() == 0);

	bool caught = false;
	try { empty.popBack(); } catch (const std::out_of_range&) { caught = true; }
	assert(caught);

	caught = false;
	try { empty.at(0); } catch (const std::out_of_range&) { caught = true; }
	assert(caught);

	caught = false;
	try { empty.removeAt(0); } catch (const std::out_of_range&) { caught = true; }
	assert(caught);

	caught = false;
	try { empty.insertAt(1, 5); } catch (const std::out_of_range&) { caught = true; }
	assert(caught);

	DynamicArray<int> zeroCap(0);
	zeroCap.pushBack(10);
	zeroCap.pushBack(20);
	assert(zeroCap.getSize() == 2);
	assert(zeroCap[0] == 10 && zeroCap[1] == 20);

	DynamicArray<int> arr;
	for (int i = 0; i < 20; i++) {
		arr.pushBack(i * 2);
	}
	const DynamicArray<int>& constArr = arr;
	assert(constArr.getSize() == 20);
	assert(constArr.at(5) == 10);

	caught = false;
	try { constArr.at(20); } catch (const std::out_of_range&) { caught = true; }
	assert(caught);

	arr.insertAt(0, 999);
	arr.insertAt(10, 555);
	arr.insertAt(arr.getSize(), 777);
	assert(arr.getSize() == 23);
	assert(arr[0] == 999 && arr[10] == 555 && arr[22] == 777);

	arr.removeAt(0);
	arr.removeAt(arr.getSize() - 1);
	arr.popBack();
	assert(arr.getSize() == 20);
	assert(arr[0] == 0);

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
		assert(tracked.isEmpty());
	}
	assert(MemoryTracker::getActiveCount() == 0);

	printOk("DynamicArray: вставка, удаление, границы и исключения");
}

static void testDynamicArrayCopyMove() {
	DynamicArray<int> arr;
	for (int i = 0; i < 15; i++) {
		arr.pushBack(i + 1);
	}

	DynamicArray<int> copyArr(arr);
	copyArr[0] = -100;
	assert(arr[0] == 1);
	assert(copyArr[0] == -100);

	auto& selfCopy = copyArr;
	copyArr = selfCopy;
	assert(copyArr.getSize() == 15);
	assert(copyArr[0] == -100);

	DynamicArray<int> assignArr;
	assignArr = copyArr;
	assignArr[1] = -200;
	assert(copyArr[1] == 2);
	assert(assignArr[1] == -200);

	DynamicArray<int> movedArr(std::move(assignArr));
	assert(movedArr.getSize() == 15);
	assert(assignArr.isEmpty());

	assignArr.pushBack(55);
	assert(assignArr.getSize() == 1 && assignArr[0] == 55);

	auto& selfMove = movedArr;
	movedArr = std::move(selfMove);
	assert(movedArr.getSize() == 15);

	DynamicArray<int> moveAssign;
	moveAssign = std::move(movedArr);
	assert(moveAssign.getSize() == 15);
	assert(movedArr.isEmpty());

	printOk("DynamicArray: копирование, перемещение и самоприсваивание");
}

static void testPersonModels() {
	PersonID id1(1000, 10);
	PersonID id1Copy(1000, 10);
	PersonID id2(1000, 20);
	PersonID id3(2000, 1);

	assert(id1 == id1Copy);
	assert(!(id1 != id1Copy));
	assert(!(id1 < id1Copy));
	assert(id1 != id2);
	assert(id1 < id2);
	assert(!(id2 < id1));
	assert(id2 < id3);

	Student s1(id1, "Oleg", "Morozov", 4.8);
	Student sSame(id1, "Boris", "Volkov", 3.1);
	Student sHigh(id2, "Oleg", "Morozov", 4.8);
	assert(s1.getID() == id1);
	assert(s1.getFirstName() == "Oleg");
	assert(s1.getLastName() == "Morozov");
	assert(s1.getGPA() == 4.8);
	assert(s1 == sSame);
	assert(s1 != sHigh);
	assert(s1 < sHigh);

	Teacher t1(id3, "Victor", "Gromov", "Math");
	Teacher tLow(id2, "Fedor", "Zhukov", "Physics");
	assert(t1.getID() == id3);
	assert(t1.getDepartment() == "Math");
	assert(tLow < t1);
	assert(t1 != tLow);

	std::ostringstream ossS;
	ossS << s1;
	assert(ossS.str().find("[1000-10]") != std::string::npos);
	assert(ossS.str().find("Morozov") != std::string::npos);

	std::ostringstream ossT;
	ossT << t1;
	assert(ossT.str().find("[2000-1]") != std::string::npos);
	assert(ossT.str().find("Math") != std::string::npos);

	printOk("PersonID, Student, Teacher: сравнение по ID и вывод в поток");
}

static void testPairAndHasher() {
	Pair<int, int> pZero;
	Pair<int, int> pEq(0, 0);
	Pair<int, int> pDiffVal(0, 1);
	Pair<int, int> pDiffKey(1, 0);
	assert(pZero.key == 0 && pZero.value == 0);
	assert(pZero == pEq);
	assert(!(pZero == pDiffVal));
	assert(!(pZero == pDiffKey));

	std::string text = "moved";
	Pair<int, std::string> pMove(5, std::move(text));
	assert(pMove.key == 5);
	assert(pMove.value == "moved");

	Hasher<int> intHash;
	assert(intHash(123) == intHash(123));
	assert(intHash(123) != intHash(124));

	Hasher<std::string> strHash;
	assert(strHash("Morozov") == strHash("Morozov"));
	assert(strHash("Morozov") != strHash("Volkov"));
	assert(strHash("ab") != strHash("ba"));

	Hasher<PersonID> idHash;
	assert(idHash(PersonID(4501, 10)) == idHash(PersonID(4501, 10)));
	assert(idHash(PersonID(4501, 10)) != idHash(PersonID(4501, 11)));
	assert(idHash(PersonID(1, 2)) != idHash(PersonID(2, 1)));

	printOk("Pair и Hasher: равенство пар, move и детерминизм хеша");
}

static void testHashTableOps() {
	HashTableChaining<int, int> smallCap(0);
	HashTableChaining<int, int> bigCap(64);
	assert(smallCap.getCapacity() == 16);
	assert(bigCap.getCapacity() == 64);

	HashTableChaining<int, std::string> ht;
	assert(ht.getCount() == 0);
	assert(!ht.containsKey(1));
	assert(ht.getLoadFactor() == 0.0);

	bool caught = false;
	try { ht.get(1); } catch (const std::out_of_range&) { caught = true; }
	assert(caught);

	caught = false;
	try { ht.remove(1); } catch (const std::out_of_range&) { caught = true; }
	assert(caught);

	for (int i = 0; i < 40; i++) {
		int key = i;
		std::string val = "val_" + std::to_string(i);
		if (i % 2 == 0) {
			ht.add(key, val);
		} else {
			ht.add(std::move(key), std::move(val));
		}
	}
	assert(ht.getCount() == 40);
	assert(ht.getLoadFactor() > 0.0);

	ht.add(10, std::string("updated"));
	assert(ht.getCount() == 40);
	assert(ht.get(10) == "updated");

	ht.get(10) = "mutated";
	const HashTableChaining<int, std::string>& constHt = ht;
	assert(constHt.get(10) == "mutated");

	caught = false;
	try { constHt.get(9999); } catch (const std::out_of_range&) { caught = true; }
	assert(caught);

	ht.remove(10);
	assert(ht.getCount() == 39);
	assert(!ht.containsKey(10));

	ht.clear();
	assert(ht.getCount() == 0);
	assert(ht.getCapacity() == 16);

	ht.add(99, std::string("ok"));
	assert(ht.getCount() == 1 && ht.get(99) == "ok");

	printOk("HashTable: add/get/remove, перезапись ключа и clear");
}

static void testHashTableCollisions() {
	HashTableChaining<int, int, ConstantHasher> ht;
	for (int i = 0; i < 40; i++) {
		ht.add(i, i * 100);
	}
	assert(ht.getCount() == 40);
	assert(ht.getCapacity() > 16);

	assert(!ht.containsKey(999));
	bool caught = false;
	try { ht.get(999); } catch (const std::out_of_range&) { caught = true; }
	assert(caught);

	caught = false;
	try { ht.remove(999); } catch (const std::out_of_range&) { caught = true; }
	assert(caught);

	ht.add(0, 1111);
	ht.add(20, 7777);
	ht.add(39, 9999);
	assert(ht.getCount() == 40);
	assert(ht.get(20) == 7777);

	ht.remove(0);
	ht.remove(20);
	ht.remove(39);
	assert(ht.getCount() == 37);
	assert(!ht.containsKey(0) && !ht.containsKey(20) && !ht.containsKey(39));

	for (int i = 1; i < 39; i++) {
		if (i == 20) continue;
		assert(ht.containsKey(i));
		assert(ht.get(i) == i * 100);
	}

	printOk("HashTable: 100% коллизии в одной корзине (ConstantHasher)");
}

static void testHashTableRehash() {
	HashTableChaining<int, int> ht;
	assert(ht.getCapacity() == 16);

	for (int i = 0; i < 12; i++) {
		ht.add(i * 16, i * 10);
	}
	assert(ht.getCount() == 12);
	assert(ht.getCapacity() == 16);

	ht.add(0, 555);
	assert(ht.getCount() == 12);
	assert(ht.getCapacity() == 16);
	assert(ht.get(0) == 555);

	ht.add(12 * 16, 120);
	assert(ht.getCount() == 13);
	assert(ht.getCapacity() == 32);

	ht.remove(12 * 16);
	assert(ht.getCount() == 12);
	assert(ht.getCapacity() == 32);

	for (int i = 6; i < 12; i++) {
		ht.remove(i * 16);
	}
	assert(ht.getCount() == 6);
	assert(ht.getCapacity() == 16);

	for (int i = 0; i < 6; i++) {
		ht.remove(i * 16);
	}
	assert(ht.getCount() == 0);
	assert(ht.getCapacity() == 16);

	printOk("HashTable: пороги 0.75/0.20, rehash и защита от дерганий");
}

static void testHashTableIteratorAndCopy() {
	HashTableChaining<int, int> emptyHt;
	auto emptyIt = emptyHt.getIterator();
	Pair<int, int> dummy;
	assert(!emptyIt->hasNext());
	assert(!emptyIt->next());
	assert(!emptyIt->tryGetCurrentItem(dummy));

	bool caught = false;
	try { emptyIt->getCurrentItem(); } catch (const std::out_of_range&) { caught = true; }
	assert(caught);

	HashTableChaining<int, int> ht;
	for (int i = 1; i <= 50; i++) {
		ht.add(i, i * 2);
	}

	auto it = ht.getIterator();
	caught = false;
	try { it->getCurrentItem(); } catch (const std::out_of_range&) { caught = true; }
	assert(caught);

	int sum = 0;
	size_t visited = 0;
	while (it->hasNext()) {
		assert(it->next());
		Pair<int, int> p;
		assert(it->tryGetCurrentItem(p));
		assert(it->getCurrentItem().key == p.key);
		sum += p.key;
		visited++;
	}
	assert(visited == 50);
	assert(sum == 50 * 51 / 2);
	assert(!it->next());

	caught = false;
	try { it->getCurrentItem(); } catch (const std::out_of_range&) { caught = true; }
	assert(caught);

	HashTableChaining<int, int> copyHt(ht);
	copyHt.add(1, 9999);
	assert(ht.get(1) == 2);
	assert(copyHt.get(1) == 9999);

	auto& selfCopy = copyHt;
	copyHt = selfCopy;
	assert(copyHt.getCount() == 50);

	HashTableChaining<int, int> movedHt(std::move(copyHt));
	assert(movedHt.getCount() == 50);
	assert(copyHt.getCount() == 0);
	assert(copyHt.getCapacity() == 0);
	assert(copyHt.getLoadFactor() == 0.0);
	assert(!copyHt.containsKey(1));

	caught = false;
	try { copyHt.get(1); } catch (const std::out_of_range&) { caught = true; }
	assert(caught);

	copyHt.add(7, 77);
	assert(copyHt.getCount() == 1);
	assert(copyHt.getCapacity() == 16);
	assert(copyHt.get(7) == 77);

	HashTableChaining<int, int> moveAssign;
	moveAssign = std::move(movedHt);
	assert(moveAssign.getCount() == 50);
	assert(movedHt.getCount() == 0);

	printOk("HashTable: итератор, копирование и состояние после move");
}

static void testSortedSequenceOps() {
	SortedSequence<int> seq;
	assert(seq.getIsEmpty());
	assert(seq.getLength() == 0);
	assert(seq.indexOf(10) == -1);
	assert(seq.lowerBound(10) == 0);
	assert(!seq.remove(10));

	bool caught = false;
	try { seq.getFirst(); } catch (const std::out_of_range&) { caught = true; }
	assert(caught);

	caught = false;
	try { seq.getLast(); } catch (const std::out_of_range&) { caught = true; }
	assert(caught);

	caught = false;
	try { seq.get(0); } catch (const std::out_of_range&) { caught = true; }
	assert(caught);

	caught = false;
	try { seq.getSubsequence(0, 0); } catch (const std::out_of_range&) { caught = true; }
	assert(caught);

	for (int i = 20; i >= 1; i--) {
		seq.add(i);
	}
	assert(seq.getLength() == 20);
	assert(seq.getFirst() == 1 && seq.getLast() == 20);
	for (size_t i = 0; i < 20; i++) {
		assert(seq.get(i) == static_cast<int>(i + 1));
	}

	auto sub = seq.getSubsequence(4, 9);
	assert(sub->getLength() == 6);
	assert(sub->getFirst() == 5 && sub->getLast() == 10);

	auto singleSub = seq.getSubsequence(7, 7);
	assert(singleSub->getLength() == 1 && singleSub->getFirst() == 8);

	caught = false;
	try { seq.getSubsequence(8, 3); } catch (const std::out_of_range&) { caught = true; }
	assert(caught);

	caught = false;
	try { seq.getSubsequence(0, 20); } catch (const std::out_of_range&) { caught = true; }
	assert(caught);

	seq.clear();
	seq.add(10);
	seq.add(5);
	seq.add(10);
	seq.add(1);
	seq.add(5);
	assert(seq.get(0) == 1 && seq.get(1) == 5 && seq.get(2) == 5);
	assert(seq.get(3) == 10 && seq.get(4) == 10);
	assert(seq.lowerBound(5) == 1);
	assert(seq.lowerBound(10) == 3);
	assert(seq.remove(5));
	assert(seq.getLength() == 4);
	assert(seq.indexOf(5) >= 0);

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
		assert(seq.getLength() == n);
		assert(seq.indexOf(-2) == -1);
		assert(seq.lowerBound(-2) == 0);
		assert(seq.indexOf(static_cast<int>(n * 2)) == -1);
		assert(seq.lowerBound(static_cast<int>(n * 2)) == n);

		for (size_t i = 0; i < n; i++) {
			int present = static_cast<int>(i * 2);
			int missing = present + 1;
			assert(seq.indexOf(present) == static_cast<int>(i));
			assert(seq.lowerBound(present) == i);
			assert(seq.indexOf(missing) == -1);
			assert(seq.lowerBound(missing) == i + 1);
		}
	}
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
	assert(caught);

	caught = false;
	try { SortedSequence<int>(SearchMode::RATIO, 3, 0); } catch (const std::invalid_argument&) { caught = true; }
	assert(caught);

	SortedSequence<int> seq;
	caught = false;
	try { seq.setSearchMode(SearchMode::RATIO, 0, 5); } catch (const std::invalid_argument&) { caught = true; }
	assert(caught);

	printOk("SortedSequence: 4 режима поиска (1/2, золотое, Фибоначчи, p:q)");
}

static void testSortedSequenceIteratorAndCopy() {
	SortedSequence<int> seq;
	for (int i = 10; i >= 1; i--) {
		seq.add(i);
	}
	assert(seq.remove(5));
	assert(!seq.remove(5));
	seq.removeAt(0);
	seq.removeAt(seq.getLength() - 1);
	assert(seq.getLength() == 7);
	assert(seq.getFirst() == 2 && seq.getLast() == 9);

	bool caught = false;
	try { seq.removeAt(7); } catch (const std::out_of_range&) { caught = true; }
	assert(caught);

	auto it = seq.getIterator();
	caught = false;
	try { it->getCurrentItem(); } catch (const std::out_of_range&) { caught = true; }
	assert(caught);

	int prev = -1;
	size_t count = 0;
	while (it->next()) {
		int cur = it->getCurrentItem();
		int tmp = 0;
		assert(it->tryGetCurrentItem(tmp));
		assert(tmp == cur);
		assert(cur > prev);
		prev = cur;
		count++;
	}
	assert(count == 7);
	assert(!it->hasNext());

	SortedSequence<int> copySeq(seq);
	copySeq.add(100);
	assert(seq.getLast() == 9);
	assert(copySeq.getLast() == 100);

	SortedSequence<int> moveSeq(std::move(copySeq));
	assert(moveSeq.getLast() == 100);
	assert(copySeq.getIsEmpty());

	copySeq.add(77);
	assert(copySeq.getLength() == 1 && copySeq.getFirst() == 77);

	printOk("SortedSequence: удаление, итератор, копирование и move");
}

static void checkDictionary(IDictionary<int, std::string>& dict) {
	assert(dict.getCount() == 0);
	assert(!dict.containsKey(1));

	bool caught = false;
	try { dict.get(1); } catch (const std::out_of_range&) { caught = true; }
	assert(caught);

	caught = false;
	try { dict.remove(1); } catch (const std::out_of_range&) { caught = true; }
	assert(caught);

	for (int i = 0; i < 60; i++) {
		int key = (i * 23) % 60;
		std::string val = "item_" + std::to_string(key);
		if (i % 2 == 0) {
			dict.add(key, val);
		} else {
			dict.add(std::move(key), std::move(val));
		}
	}
	assert(dict.getCount() == 60);

	for (int i = 0; i < 60; i++) {
		assert(dict.containsKey(i));
		assert(dict.get(i) == "item_" + std::to_string(i));
	}

	dict.add(0, std::string("first_upd"));
	dict.add(59, std::string("last_upd"));
	assert(dict.getCount() == 60);
	assert(dict.get(0) == "first_upd");
	assert(dict.get(59) == "last_upd");

	auto it = dict.getIterator();
	int sum = 0;
	size_t cnt = 0;
	while (it->next()) {
		Pair<int, std::string> p;
		assert(it->tryGetCurrentItem(p));
		sum += p.key;
		cnt++;
	}
	assert(cnt == 60 && sum == 59 * 60 / 2);

	for (int i = 0; i < 45; i++) {
		dict.remove(i);
	}
	assert(dict.getCount() == 15);
	for (int i = 0; i < 60; i++) {
		assert(dict.containsKey(i) == (i >= 45));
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
		assert(k > prevKey);
		prevKey = k;
	}

	d1.get(59) = "mutated";
	const SortedSeqDictionary<int, std::string>& constD1 = d1;
	assert(constD1.get(59) == "mutated");

	d1.setSearchMode(SearchMode::FIBONACCI);
	assert(d1.getSearchMode() == SearchMode::FIBONACCI);

	SortedSeqDictionary<int, std::string> copyD(d1);
	copyD.add(59, std::string("copy_val"));
	assert(d1.get(59) == "mutated");
	assert(copyD.get(59) == "copy_val");

	SortedSeqDictionary<int, std::string> moveD(std::move(copyD));
	assert(moveD.get(59) == "copy_val");
	assert(copyD.getCount() == 0);

	copyD.add(7, std::string("revived"));
	assert(copyD.getCount() == 1 && copyD.get(7) == "revived");

	moveD.clear();
	assert(moveD.getCount() == 0);

	printOk("SortedSeqDictionary: 4 режима, обход по ключам и Rule of Five");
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
	assert(seqBase->getLength() == 3);
	assert(seqBase->getFirst() == 10 && seqBase->getLast() == 30);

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
		assert(MemoryTracker::getActiveCount() >= 90);
	}
	assert(MemoryTracker::getActiveCount() == 0);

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

	assert(hashId.get(PersonID(4501, 105)) == 2);
	assert(sortedId.get(PersonID(4501, 105)) == 2);
	assert(!hashId.containsKey(PersonID(9999, 1)));
	assert(hashName.get("Morozov").getSize() == 2);
	assert(sortedName.get("Morozov").getSize() == 2);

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
		assert(ht.getCount() == 1000 && sd.getCount() == 1000 && seq.getLength() == 1000);

		for (int i = 0; i < 1000; i++) {
			assert(ht.containsKey(i) && sd.containsKey(i));
			assert(seq.indexOf(MemoryTracker(i)) == i);
		}
		for (int i = 0; i < 800; i++) {
			ht.remove(i);
			sd.remove(i);
		}
		assert(ht.getCount() == 200 && sd.getCount() == 200);

		HashTableChaining<int, MemoryTracker> htCopy(ht);
		HashTableChaining<int, MemoryTracker> htMove(std::move(htCopy));
		SortedSeqDictionary<int, MemoryTracker> sdCopy(sd);
		SortedSeqDictionary<int, MemoryTracker> sdMove(std::move(sdCopy));
		assert(htMove.getCount() == 200 && sdMove.getCount() == 200);
	}
	assert(MemoryTracker::getActiveCount() == 0);

	printOk("Стресс-тест (1000 элементов) и контроль утечек MemoryTracker");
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

	printSection("5. Интеграция и стресс-тест");
	testPolymorphismAndIndexing();
	testStressAndLeaks();

	std::cout << "\n" << GREEN << "Все 16 тестов пройдены успешно! Утечек: 0." << RESET << "\n";
	return 0;
}