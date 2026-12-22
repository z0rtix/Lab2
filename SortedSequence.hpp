#ifndef SORTED_SEQUENCE_HPP
#define SORTED_SEQUENCE_HPP


#include "DynamicArray.hpp"
#include "Interfaces.hpp"

#include <cstddef>
#include <stdexcept>
#include <utility>


enum class SearchMode {
	HALF,
	GOLDEN_RATIO,
	RATIO,
	FIBONACCI
};

template <typename K, typename V>
class SortedSeqDictionary;

template <typename T>
class SortedSequence : public ISortedSequence<T> {
	private:
		DynamicArray<T> data;
		SearchMode mode = SearchMode::HALF;
		size_t ratioP = 1;
		size_t ratioQ = 1;

		template <typename K, typename V>
		friend class SortedSeqDictionary;

		size_t computeOffset(size_t len) const {
			size_t offset = 0;
			if (mode == SearchMode::HALF) {
				offset = len / 2;
			} else if (mode == SearchMode::GOLDEN_RATIO) {
				offset = static_cast<size_t>(static_cast<double>(len) * 0.38196601125);
			} else if (mode == SearchMode::RATIO) {
				long double num = static_cast<long double>(len) * static_cast<long double>(ratioP);
				long double den = static_cast<long double>(ratioP) + static_cast<long double>(ratioQ);
				offset = static_cast<size_t>(num / den);
			} else {
				offset = len / 2;
			}
			if (offset >= len) {
				offset = len - 1;
			}
			return offset;
		}

		int fibonacciSearch(const T& element) const {
			size_t n = data.getSize();
			if (n == 0) {
				return -1;
			}
			size_t fibM2 = 0;
			size_t fibM1 = 1;
			size_t fibM = 1;
			while (fibM < n) {
				fibM2 = fibM1;
				fibM1 = fibM;
				fibM = fibM1 + fibM2;
			}
			size_t base = 0;
			while (fibM > 1 && base < n) {
				size_t i = base + fibM2 - 1;
				if (i >= n) {
					i = n - 1;
				}
				if (data[i] < element) {
					base = i + 1;
					fibM = fibM1;
					fibM1 = fibM2;
					fibM2 = fibM - fibM1;
				} else if (element < data[i]) {
					fibM = fibM2;
					fibM1 = fibM1 - fibM2;
					fibM2 = fibM - fibM1;
				} else {
					return static_cast<int>(i);
				}
			}
			if (fibM1 == 1 && base < n && !(data[base] < element) && !(element < data[base])) {
				return static_cast<int>(base);
			}
			return -1;
		}

		size_t fibonacciLowerBound(const T& element) const {
			size_t n = data.getSize();
			if (n == 0) {
				return 0;
			}
			size_t fibM2 = 0;
			size_t fibM1 = 1;
			size_t fibM = 1;
			while (fibM < n) {
				fibM2 = fibM1;
				fibM1 = fibM;
				fibM = fibM1 + fibM2;
			}
			size_t base = 0;
			size_t ans = n;
			while (fibM > 1 && base < n) {
				size_t i = base + fibM2 - 1;
				if (i >= n) {
					i = n - 1;
				}
				if (data[i] < element) {
					base = i + 1;
					fibM = fibM1;
					fibM1 = fibM2;
					fibM2 = fibM - fibM1;
				} else {
					ans = i;
					fibM = fibM2;
					fibM1 = fibM1 - fibM2;
					fibM2 = fibM - fibM1;
				}
			}
			if (fibM1 == 1 && base < n && !(data[base] < element)) {
				if (base < ans) {
					ans = base;
				}
			}
			return ans;
		}

		class Iterator : public IIterator<T> {
			private:
				const DynamicArray<T>* data;
				size_t index = 0;
				bool started = false;
				bool valid = false;

			public:
				explicit Iterator(const DynamicArray<T>* seqData) : data(seqData) {}

				T getCurrentItem() const override {
					if (!valid) {
						throw std::out_of_range("Iterator is out of bounds in SortedSequence");
					}
					return (*data)[index];
				}

				bool hasNext() const override {
					if (!started) {
						return data->getSize() > 0;
					}
					if (!valid) {
						return false;
					}
					return index + 1 < data->getSize();
				}

				bool next() override {
					if (!started) {
						started = true;
						index = 0;
						valid = data->getSize() > 0;
						return valid;
					}
					if (valid && index + 1 < data->getSize()) {
						index++;
						return true;
					}
					valid = false;
					return false;
				}

				bool tryGetCurrentItem(T& element) const override {
					if (!valid) {
						return false;
					}
					element = (*data)[index];
					return true;
				}
		};

	public:
		explicit SortedSequence(SearchMode searchMode = SearchMode::HALF, size_t p = 1, size_t q = 1)
			: mode(searchMode), ratioP(p), ratioQ(q) {
			if (searchMode == SearchMode::RATIO && (p == 0 || q == 0)) {
				throw std::invalid_argument("Ratio parameters must be positive");
			}
		}

		~SortedSequence() override = default;

		SortedSequence(const SortedSequence& other)
			: ISortedSequence<T>(),
			  data(other.data),
			  mode(other.mode),
			  ratioP(other.ratioP),
			  ratioQ(other.ratioQ) {}

		SortedSequence& operator=(const SortedSequence& other) {
			if (this != &other) {
				SortedSequence tmp(other);
				*this = std::move(tmp);
			}
			return *this;
		}

		SortedSequence(SortedSequence&& other) noexcept
			: ISortedSequence<T>(),
			  data(std::move(other.data)),
			  mode(other.mode),
			  ratioP(other.ratioP),
			  ratioQ(other.ratioQ) {}

		SortedSequence& operator=(SortedSequence&& other) noexcept {
			if (this != &other) {
				data = std::move(other.data);
				mode = other.mode;
				ratioP = other.ratioP;
				ratioQ = other.ratioQ;
			}
			return *this;
		}

		void setSearchMode(SearchMode searchMode, size_t p = 1, size_t q = 1) {
			if (searchMode == SearchMode::RATIO && (p == 0 || q == 0)) {
				throw std::invalid_argument("Ratio parameters must be positive");
			}
			mode = searchMode;
			ratioP = p;
			ratioQ = q;
		}

		SearchMode getSearchMode() const noexcept { return mode; }
		size_t getLength() const noexcept override { return data.getSize(); }
		size_t getCapacity() const noexcept { return data.getCapacity(); }
		bool getIsEmpty() const noexcept override { return data.isEmpty(); }

		const T& get(size_t index) const override {
			return data.at(index);
		}

		const T& getFirst() const override {
			if (data.isEmpty()) {
				throw std::out_of_range("SortedSequence is empty");
			}
			return data[0];
		}

		const T& getLast() const override {
			if (data.isEmpty()) {
				throw std::out_of_range("SortedSequence is empty");
			}
			return data[data.getSize() - 1];
		}

		size_t lowerBound(const T& element) const {
			if (mode == SearchMode::FIBONACCI) {
				return fibonacciLowerBound(element);
			}
			size_t left = 0;
			size_t right = data.getSize();
			while (left < right) {
				size_t mid = left + computeOffset(right - left);
				if (data[mid] < element) {
					left = mid + 1;
				} else {
					right = mid;
				}
			}
			return left;
		}

		int indexOf(const T& element) const override {
			if (mode == SearchMode::FIBONACCI) {
				return fibonacciSearch(element);
			}
			size_t left = 0;
			size_t right = data.getSize();
			while (left < right) {
				size_t mid = left + computeOffset(right - left);
				if (data[mid] < element) {
					left = mid + 1;
				} else if (element < data[mid]) {
					right = mid;
				} else {
					return static_cast<int>(mid);
				}
			}
			return -1;
		}

		UnqPtr<ISortedSequence<T>> getSubsequence(size_t startIndex, size_t endIndex) const override {
			if (data.isEmpty() || startIndex > endIndex || endIndex >= data.getSize()) {
				throw std::out_of_range("Invalid subsequence range in SortedSequence");
			}
			UnqPtr<ISortedSequence<T>> sub(new SortedSequence<T>(mode, ratioP, ratioQ));
			for (size_t i = startIndex; i <= endIndex; i++) {
				sub->add(data[i]);
			}
			return sub;
		}

		void add(const T& element) override {
			if (data.isEmpty() || !(element < data[data.getSize() - 1])) {
				data.pushBack(element);
				return;
			}
			size_t pos = lowerBound(element);
			data.insertAt(pos, element);
		}

		void add(T&& element) override {
			if (data.isEmpty() || !(element < data[data.getSize() - 1])) {
				data.pushBack(std::move(element));
				return;
			}
			size_t pos = lowerBound(element);
			data.insertAt(pos, std::move(element));
		}

		void removeAt(size_t index) {
			data.removeAt(index);
		}

		bool remove(const T& element) {
			int idx = indexOf(element);
			if (idx < 0) {
				return false;
			}
			data.removeAt(static_cast<size_t>(idx));
			return true;
		}

		void clear() noexcept {
			data.clear();
		}

		UnqPtr<IIterator<T>> getIterator() const override {
			return UnqPtr<IIterator<T>>(new Iterator(&data));
		}
};

template <typename K, typename V>
class SortedSeqDictionary : public IDictionary<K, V> {
	private:
		struct Entry {
			K key{};
			V value{};

			Entry() = default;
			Entry(const K& k, const V& v) : key(k), value(v) {}
			Entry(K&& k, V&& v) : key(std::move(k)), value(std::move(v)) {}
			explicit Entry(const K& k) : key(k), value() {}

			bool operator<(const Entry& other) const {
				return key < other.key;
			}
		};

		SortedSequence<Entry> seq;

		class Iterator : public IIterator<Pair<K, V>> {
			private:
				const SortedSequence<Entry>* seqPtr;
				size_t index = 0;
				bool started = false;
				bool valid = false;

			public:
				explicit Iterator(const SortedSequence<Entry>* sequence) : seqPtr(sequence) {}

				Pair<K, V> getCurrentItem() const override {
					if (!valid) {
						throw std::out_of_range("Iterator is out of bounds in SortedSeqDictionary");
					}
					const Entry& item = seqPtr->get(index);
					return Pair<K, V>(item.key, item.value);
				}

				bool hasNext() const override {
					if (!started) {
						return seqPtr->getLength() > 0;
					}
					if (!valid) {
						return false;
					}
					return index + 1 < seqPtr->getLength();
				}

				bool next() override {
					if (!started) {
						started = true;
						index = 0;
						valid = seqPtr->getLength() > 0;
						return valid;
					}
					if (valid && index + 1 < seqPtr->getLength()) {
						index++;
						return true;
					}
					valid = false;
					return false;
				}

				bool tryGetCurrentItem(Pair<K, V>& element) const override {
					if (!valid) {
						return false;
					}
					const Entry& item = seqPtr->get(index);
					element = Pair<K, V>(item.key, item.value);
					return true;
				}
		};

	public:
		explicit SortedSeqDictionary(SearchMode searchMode = SearchMode::HALF, size_t p = 1, size_t q = 1)
			: seq(searchMode, p, q) {}

		~SortedSeqDictionary() override = default;

		SortedSeqDictionary(const SortedSeqDictionary& other)
			: IDictionary<K, V>(), seq(other.seq) {}

		SortedSeqDictionary& operator=(const SortedSeqDictionary& other) {
			if (this != &other) {
				SortedSeqDictionary tmp(other);
				*this = std::move(tmp);
			}
			return *this;
		}

		SortedSeqDictionary(SortedSeqDictionary&& other) noexcept
			: IDictionary<K, V>(), seq(std::move(other.seq)) {}

		SortedSeqDictionary& operator=(SortedSeqDictionary&& other) noexcept {
			if (this != &other) {
				seq = std::move(other.seq);
			}
			return *this;
		}

		void setSearchMode(SearchMode searchMode, size_t p = 1, size_t q = 1) {
			seq.setSearchMode(searchMode, p, q);
		}

		SearchMode getSearchMode() const noexcept { return seq.getSearchMode(); }
		size_t getCount() const noexcept override { return seq.getLength(); }
		size_t getCapacity() const noexcept override { return seq.getCapacity(); }

		bool containsKey(const K& key) const override {
			return seq.indexOf(Entry(key)) >= 0;
		}

		V& get(const K& key) override {
			int idx = seq.indexOf(Entry(key));
			if (idx < 0) {
				throw std::out_of_range("Key not found in SortedSeqDictionary::get");
			}
			return seq.data[static_cast<size_t>(idx)].value;
		}

		const V& get(const K& key) const override {
			int idx = seq.indexOf(Entry(key));
			if (idx < 0) {
				throw std::out_of_range("Key not found in SortedSeqDictionary::get");
			}
			return seq.get(static_cast<size_t>(idx)).value;
		}

		void add(const K& key, const V& value) override {
			if (seq.getIsEmpty() || seq.getLast().key < key) {
				seq.data.pushBack(Entry(key, value));
				return;
			}
			size_t idx = seq.lowerBound(Entry(key));
			if (idx < seq.getLength() && !(key < seq.get(idx).key)) {
				seq.data[idx].value = value;
				return;
			}
			seq.data.insertAt(idx, Entry(key, value));
		}

		void add(K&& key, V&& value) override {
			if (seq.getIsEmpty() || seq.getLast().key < key) {
				seq.data.pushBack(Entry(std::move(key), std::move(value)));
				return;
			}
			size_t idx = seq.lowerBound(Entry(key));
			if (idx < seq.getLength() && !(key < seq.get(idx).key)) {
				seq.data[idx].value = std::move(value);
				return;
			}
			seq.data.insertAt(idx, Entry(std::move(key), std::move(value)));
		}

		void remove(const K& key) override {
			int idx = seq.indexOf(Entry(key));
			if (idx < 0) {
				throw std::out_of_range("Key not found in SortedSeqDictionary::remove");
			}
			seq.removeAt(static_cast<size_t>(idx));
		}

		void clear() noexcept {
			seq.clear();
		}

		UnqPtr<IIterator<Pair<K, V>>> getIterator() const override {
			return UnqPtr<IIterator<Pair<K, V>>>(new Iterator(&seq));
		}
};


#endif