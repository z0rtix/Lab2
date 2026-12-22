#ifndef HASH_TABLE_CHAINING_HPP
#define HASH_TABLE_CHAINING_HPP


#include "DynamicArray.hpp"
#include "Interfaces.hpp"

#include <cstddef>
#include <stdexcept>
#include <type_traits>
#include <utility>


template <typename K, typename V, typename Hash = Hasher<K>>
class HashTableChaining : public IDictionary<K, V> {
	private:
		static constexpr size_t minCapacity = 16;

		DynamicArray<DynamicArray<Pair<K, V>>> buckets;
		size_t count = 0;
		size_t capacity = 0;
		Hash hasher;

		size_t getBucketIndex(const K& key, size_t cap) const {
			return hasher(key) % cap;
		}

		void rehash(size_t newCapacity) {
			if (newCapacity < minCapacity) {
				newCapacity = minCapacity;
			}
			DynamicArray<size_t> bucketSizes;
			bucketSizes.resize(newCapacity);
			for (size_t i = 0; i < buckets.getSize(); i++) {
				for (size_t j = 0; j < buckets[i].getSize(); j++) {
					size_t idx = getBucketIndex(buckets[i][j].key, newCapacity);
					bucketSizes[idx]++;
				}
			}

			DynamicArray<DynamicArray<Pair<K, V>>> newBuckets;
			newBuckets.resize(newCapacity);
			for (size_t b = 0; b < newCapacity; b++) {
				if (bucketSizes[b] > 0) {
					newBuckets[b].reserve(bucketSizes[b]);
				}
			}

			for (size_t i = 0; i < buckets.getSize(); i++) {
				for (size_t j = 0; j < buckets[i].getSize(); j++) {
					size_t idx = getBucketIndex(buckets[i][j].key, newCapacity);
					if constexpr (std::is_nothrow_move_constructible_v<K> &&
					              std::is_nothrow_move_constructible_v<V> &&
					              std::is_nothrow_move_assignable_v<K> &&
					              std::is_nothrow_move_assignable_v<V>) {
						newBuckets[idx].pushBack(std::move(buckets[i][j]));
					} else {
						newBuckets[idx].pushBack(buckets[i][j]);
					}
				}
			}
			buckets = std::move(newBuckets);
			capacity = newCapacity;
		}

		class Iterator : public IIterator<Pair<K, V>> {
			private:
				const DynamicArray<DynamicArray<Pair<K, V>>>* buckets;
				size_t bucketIndex = 0;
				size_t itemIndex = 0;
				bool started = false;
				bool valid = false;

				bool findNextPosition(size_t startBucket, size_t startItem, size_t& outBucket, size_t& outItem) const {
					size_t b = startBucket;
					size_t it = startItem;
					while (b < buckets->getSize()) {
						if (it < (*buckets)[b].getSize()) {
							outBucket = b;
							outItem = it;
							return true;
						}
						b++;
						it = 0;
					}
					return false;
				}

			public:
				explicit Iterator(const DynamicArray<DynamicArray<Pair<K, V>>>* tableBuckets)
					: buckets(tableBuckets) {}

				Pair<K, V> getCurrentItem() const override {
					if (!valid) {
						throw std::out_of_range("Iterator is out of bounds in HashTableChaining");
					}
					return (*buckets)[bucketIndex][itemIndex];
				}

				bool hasNext() const override {
					size_t nextBucket = 0;
					size_t nextItem = 0;
					if (!started) {
						return findNextPosition(0, 0, nextBucket, nextItem);
					}
					if (!valid) {
						return false;
					}
					return findNextPosition(bucketIndex, itemIndex + 1, nextBucket, nextItem);
				}

				bool next() override {
					size_t nextBucket = 0;
					size_t nextItem = 0;
					if (!started) {
						started = true;
						valid = findNextPosition(0, 0, nextBucket, nextItem);
					} else if (valid) {
						valid = findNextPosition(bucketIndex, itemIndex + 1, nextBucket, nextItem);
					} else {
						return false;
					}
					if (valid) {
						bucketIndex = nextBucket;
						itemIndex = nextItem;
					}
					return valid;
				}

				bool tryGetCurrentItem(Pair<K, V>& element) const override {
					if (!valid) {
						return false;
					}
					element = (*buckets)[bucketIndex][itemIndex];
					return true;
				}
		};

	public:
		explicit HashTableChaining(size_t initialCapacity = minCapacity) {
			size_t cap = initialCapacity < minCapacity ? minCapacity : initialCapacity;
			buckets.resize(cap);
			capacity = cap;
		}

		~HashTableChaining() override = default;

		HashTableChaining(const HashTableChaining& other)
			: IDictionary<K, V>(),
			  buckets(other.buckets),
			  count(other.count),
			  capacity(other.capacity),
			  hasher(other.hasher) {}

		HashTableChaining& operator=(const HashTableChaining& other) {
			if (this != &other) {
				HashTableChaining tmp(other);
				*this = std::move(tmp);
			}
			return *this;
		}

		HashTableChaining(HashTableChaining&& other) noexcept
			: IDictionary<K, V>(),
			  buckets(std::move(other.buckets)),
			  count(other.count),
			  capacity(other.capacity),
			  hasher(std::move(other.hasher)) {
			other.count = 0;
			other.capacity = 0;
		}

		HashTableChaining& operator=(HashTableChaining&& other) noexcept {
			if (this != &other) {
				buckets = std::move(other.buckets);
				count = other.count;
				capacity = other.capacity;
				hasher = std::move(other.hasher);
				other.count = 0;
				other.capacity = 0;
			}
			return *this;
		}

		size_t getCount() const noexcept override { return count; }
		size_t getCapacity() const noexcept override { return capacity; }

		double getLoadFactor() const noexcept {
			if (capacity == 0) {
				return 0.0;
			}
			return static_cast<double>(count) / static_cast<double>(capacity);
		}

		bool containsKey(const K& key) const override {
			if (capacity == 0 || count == 0) {
				return false;
			}
			size_t idx = getBucketIndex(key, capacity);
			const DynamicArray<Pair<K, V>>& bucket = buckets[idx];
			for (size_t i = 0; i < bucket.getSize(); i++) {
				if (bucket[i].key == key) {
					return true;
				}
			}
			return false;
		}

		V& get(const K& key) override {
			if (capacity == 0 || count == 0) {
				throw std::out_of_range("Key not found in HashTableChaining::get");
			}
			size_t idx = getBucketIndex(key, capacity);
			DynamicArray<Pair<K, V>>& bucket = buckets[idx];
			for (size_t i = 0; i < bucket.getSize(); i++) {
				if (bucket[i].key == key) {
					return bucket[i].value;
				}
			}
			throw std::out_of_range("Key not found in HashTableChaining::get");
		}

		const V& get(const K& key) const override {
			if (capacity == 0 || count == 0) {
				throw std::out_of_range("Key not found in HashTableChaining::get");
			}
			size_t idx = getBucketIndex(key, capacity);
			const DynamicArray<Pair<K, V>>& bucket = buckets[idx];
			for (size_t i = 0; i < bucket.getSize(); i++) {
				if (bucket[i].key == key) {
					return bucket[i].value;
				}
			}
			throw std::out_of_range("Key not found in HashTableChaining::get");
		}

		void add(const K& key, const V& value) override {
			if (capacity == 0) {
				rehash(minCapacity);
			}
			size_t idx = getBucketIndex(key, capacity);
			DynamicArray<Pair<K, V>>& bucket = buckets[idx];
			for (size_t i = 0; i < bucket.getSize(); i++) {
				if (bucket[i].key == key) {
					bucket[i].value = value;
					return;
				}
			}
			Pair<K, V> entry(key, value);
			if ((count + 1) * 4 > capacity * 3) {
				rehash(capacity * 2);
				idx = getBucketIndex(entry.key, capacity);
			}
			buckets[idx].pushBack(std::move(entry));
			count++;
		}

		void add(K&& key, V&& value) override {
			if (capacity == 0) {
				rehash(minCapacity);
			}
			size_t idx = getBucketIndex(key, capacity);
			DynamicArray<Pair<K, V>>& bucket = buckets[idx];
			for (size_t i = 0; i < bucket.getSize(); i++) {
				if (bucket[i].key == key) {
					bucket[i].value = std::move(value);
					return;
				}
			}
			Pair<K, V> entry(std::move(key), std::move(value));
			if ((count + 1) * 4 > capacity * 3) {
				rehash(capacity * 2);
				idx = getBucketIndex(entry.key, capacity);
			}
			buckets[idx].pushBack(std::move(entry));
			count++;
		}

		void remove(const K& key) override {
			if (capacity == 0 || count == 0) {
				throw std::out_of_range("Key not found in HashTableChaining::remove");
			}
			size_t idx = getBucketIndex(key, capacity);
			DynamicArray<Pair<K, V>>& bucket = buckets[idx];
			for (size_t i = 0; i < bucket.getSize(); i++) {
				if (bucket[i].key == key) {
					bucket.removeAt(i);
					count--;
					if (capacity > minCapacity && count * 5 <= capacity) {
						rehash(capacity / 2);
					}
					return;
				}
			}
			throw std::out_of_range("Key not found in HashTableChaining::remove");
		}

		void clear() {
			DynamicArray<DynamicArray<Pair<K, V>>> newBuckets;
			newBuckets.resize(minCapacity);
			buckets = std::move(newBuckets);
			capacity = minCapacity;
			count = 0;
		}

		UnqPtr<IIterator<Pair<K, V>>> getIterator() const override {
			return UnqPtr<IIterator<Pair<K, V>>>(new Iterator(&buckets));
		}
};


#endif