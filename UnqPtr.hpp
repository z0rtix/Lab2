#ifndef UNQPTR_HPP
#define UNQPTR_HPP


#include <cstddef>


template <typename T>
class UnqPtr {
	private:
		T* ptr = nullptr;

	public:
		UnqPtr() noexcept = default;
		explicit UnqPtr(T* rawPtr) noexcept : ptr(rawPtr) {}

		~UnqPtr() noexcept {
			delete ptr;
		}

		UnqPtr(const UnqPtr&) = delete;
		UnqPtr& operator=(const UnqPtr&) = delete;

		UnqPtr(UnqPtr&& other) noexcept : ptr(other.ptr) {
			other.ptr = nullptr;
		}

		UnqPtr& operator=(UnqPtr&& other) noexcept {
			if (this != &other) {
				T* old = ptr;
				ptr = other.ptr;
				other.ptr = nullptr;
				delete old;
			}
			return *this;
		}

		T& operator*() const { return *ptr; }
		T* operator->() const noexcept { return ptr; }
		T* get() const noexcept { return ptr; }
		explicit operator bool() const noexcept { return ptr != nullptr; }

		T* release() noexcept {
			T* tmp = ptr;
			ptr = nullptr;
			return tmp;
		}

		void reset(T* rawPtr = nullptr) noexcept {
			if (ptr != rawPtr) {
				T* old = ptr;
				ptr = rawPtr;
				delete old;
			}
		}
};


template <typename T>
class UnqPtr<T[]> {
	private:
		T* ptr = nullptr;

	public:
		UnqPtr() noexcept = default;
		explicit UnqPtr(T* rawPtr) noexcept : ptr(rawPtr) {}

		~UnqPtr() noexcept {
			delete[] ptr;
		}

		UnqPtr(const UnqPtr&) = delete;
		UnqPtr& operator=(const UnqPtr&) = delete;

		UnqPtr(UnqPtr&& other) noexcept : ptr(other.ptr) {
			other.ptr = nullptr;
		}

		UnqPtr& operator=(UnqPtr&& other) noexcept {
			if (this != &other) {
				T* old = ptr;
				ptr = other.ptr;
				other.ptr = nullptr;
				delete[] old;
			}
			return *this;
		}

		T& operator[](size_t index) const { return ptr[index]; }
		T* get() const noexcept { return ptr; }
		explicit operator bool() const noexcept { return ptr != nullptr; }

		T* release() noexcept {
			T* tmp = ptr;
			ptr = nullptr;
			return tmp;
		}

		void reset(T* rawPtr = nullptr) noexcept {
			if (ptr != rawPtr) {
				T* old = ptr;
				ptr = rawPtr;
				delete[] old;
			}
		}
};


#endif