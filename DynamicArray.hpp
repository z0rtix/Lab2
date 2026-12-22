#ifndef DYNAMIC_ARRAY_HPP
#define DYNAMIC_ARRAY_HPP


#include "UnqPtr.hpp"

#include <cstddef>
#include <stdexcept>
#include <type_traits>
#include <utility>


template <typename T>
class DynamicArray {
	private:
		UnqPtr<T[]> buffer;
		size_t size = 0;
		size_t capacity = 0;

	public:
		DynamicArray() noexcept = default;

		explicit DynamicArray(size_t initialCapacity) {
			if (initialCapacity > 0) {
				reserve(initialCapacity);
			}
		}

		~DynamicArray() = default;

		DynamicArray(const DynamicArray& other)
			: buffer(other.capacity > 0 ? new T[other.capacity]() : nullptr),
			  size(other.size),
			  capacity(other.capacity) {
			for (size_t i = 0; i < size; i++) {
				buffer[i] = other.buffer[i];
			}
		}

		DynamicArray& operator=(const DynamicArray& other) {
			if (this != &other) {
				DynamicArray tmp(other);
				*this = std::move(tmp);
			}
			return *this;
		}

		DynamicArray(DynamicArray&& other) noexcept
			: buffer(std::move(other.buffer)),
			  size(other.size),
			  capacity(other.capacity) {
			other.size = 0;
			other.capacity = 0;
		}

		DynamicArray& operator=(DynamicArray&& other) noexcept {
			if (this != &other) {
				buffer = std::move(other.buffer);
				size = other.size;
				capacity = other.capacity;
				other.size = 0;
				other.capacity = 0;
			}
			return *this;
		}

		void reserve(size_t newCapacity) {
			if (newCapacity <= capacity) {
				return;
			}
			UnqPtr<T[]> newBuffer(new T[newCapacity]());
			for (size_t i = 0; i < size; i++) {
				if constexpr (std::is_nothrow_move_assignable_v<T>) {
					newBuffer[i] = std::move(buffer[i]);
				} else {
					newBuffer[i] = buffer[i];
				}
			}
			buffer = std::move(newBuffer);
			capacity = newCapacity;
		}

		void resize(size_t newSize) {
			if (newSize > capacity) {
				reserve(newSize);
			}
			for (size_t i = newSize; i < size; i++) {
				buffer[i] = T();
			}
			size = newSize;
		}

		void pushBack(const T& value) {
			T copy(value);
			if (size == capacity) {
				reserve(capacity == 0 ? 4 : capacity * 2);
			}
			buffer[size] = std::move(copy);
			size++;
		}

		void pushBack(T&& value) {
			T moved(std::move(value));
			if (size == capacity) {
				reserve(capacity == 0 ? 4 : capacity * 2);
			}
			buffer[size] = std::move(moved);
			size++;
		}

		void insertAt(size_t index, const T& value) {
			if (index > size) {
				throw std::out_of_range("Index out of range in DynamicArray::insertAt");
			}
			T copy(value);
			if (size == capacity) {
				reserve(capacity == 0 ? 4 : capacity * 2);
			}
			for (size_t i = size; i > index; i--) {
				buffer[i] = std::move(buffer[i - 1]);
			}
			buffer[index] = std::move(copy);
			size++;
		}

		void insertAt(size_t index, T&& value) {
			if (index > size) {
				throw std::out_of_range("Index out of range in DynamicArray::insertAt");
			}
			T moved(std::move(value));
			if (size == capacity) {
				reserve(capacity == 0 ? 4 : capacity * 2);
			}
			for (size_t i = size; i > index; i--) {
				buffer[i] = std::move(buffer[i - 1]);
			}
			buffer[index] = std::move(moved);
			size++;
		}

		void removeAt(size_t index) {
			if (index >= size) {
				throw std::out_of_range("Index out of range in DynamicArray::removeAt");
			}
			for (size_t i = index; i + 1 < size; i++) {
				buffer[i] = std::move(buffer[i + 1]);
			}
			buffer[size - 1] = T();
			size--;
		}

		void popBack() {
			if (size == 0) {
				throw std::out_of_range("PopBack on empty DynamicArray");
			}
			buffer[size - 1] = T();
			size--;
		}

		void clear() noexcept {
			buffer.reset();
			size = 0;
			capacity = 0;
		}

		T& at(size_t index) {
			if (index >= size) {
				throw std::out_of_range("Index out of range in DynamicArray::at");
			}
			return buffer[index];
		}

		const T& at(size_t index) const {
			if (index >= size) {
				throw std::out_of_range("Index out of range in DynamicArray::at");
			}
			return buffer[index];
		}

		T& operator[](size_t index) { return at(index); }
		const T& operator[](size_t index) const { return at(index); }
		size_t getSize() const noexcept { return size; }
		size_t getCapacity() const noexcept { return capacity; }
		bool isEmpty() const noexcept { return size == 0; }
};


#endif