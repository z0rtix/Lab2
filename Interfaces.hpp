#ifndef INTERFACES_HPP
#define INTERFACES_HPP


#include "UnqPtr.hpp"

#include <cstddef>
#include <functional>
#include <utility>


template <typename K, typename V>
struct Pair {
	K key{};
	V value{};

	Pair() = default;
	Pair(const K& k, const V& v) : key(k), value(v) {}
	Pair(K&& k, V&& v) : key(std::move(k)), value(std::move(v)) {}

	bool operator==(const Pair<K, V>& other) const {
		return key == other.key && value == other.value;
	}
};

template <typename T>
struct Hasher {
	size_t operator()(const T& key) const {
		return std::hash<T>()(key);
	}
};

template <typename T>
class IIterator {
	public:
		virtual ~IIterator() = default;
		virtual T getCurrentItem() const = 0;
		virtual bool hasNext() const = 0;
		virtual bool next() = 0;
		virtual bool tryGetCurrentItem(T& element) const = 0;
};

template <typename K, typename V>
class IDictionary {
	public:
		virtual ~IDictionary() = default;
		virtual size_t getCount() const = 0;
		virtual size_t getCapacity() const = 0;
		virtual V& get(const K& key) = 0;
		virtual const V& get(const K& key) const = 0;
		virtual bool containsKey(const K& key) const = 0;
		virtual void add(const K& key, const V& value) = 0;
		virtual void add(K&& key, V&& value) = 0;
		virtual void remove(const K& key) = 0;
		virtual UnqPtr<IIterator<Pair<K, V>>> getIterator() const = 0;
};

template <typename T>
class ISortedSequence {
	public:
		virtual ~ISortedSequence() = default;
		virtual size_t getLength() const = 0;
		virtual bool getIsEmpty() const = 0;
		virtual const T& get(size_t index) const = 0;
		virtual const T& getFirst() const = 0;
		virtual const T& getLast() const = 0;
		virtual int indexOf(const T& element) const = 0;
		virtual UnqPtr<ISortedSequence<T>> getSubsequence(size_t startIndex, size_t endIndex) const = 0;
		virtual void add(const T& element) = 0;
		virtual void add(T&& element) = 0;
		virtual UnqPtr<IIterator<T>> getIterator() const = 0;
};


#endif