#ifndef MEMORY_TRACKER_HPP
#define MEMORY_TRACKER_HPP


class MemoryTracker {
	private:
		int value = 0;

		static int& counter() noexcept {
			static int activeCount = 0;
			return activeCount;
		}

	public:
		MemoryTracker() noexcept {
			counter()++;
		}

		explicit MemoryTracker(int val) noexcept : value(val) {
			counter()++;
		}

		MemoryTracker(const MemoryTracker& other) noexcept : value(other.value) {
			counter()++;
		}

		MemoryTracker(MemoryTracker&& other) noexcept : value(other.value) {
			other.value = 0;
			counter()++;
		}

		MemoryTracker& operator=(const MemoryTracker& other) noexcept {
			if (this != &other) {
				value = other.value;
			}
			return *this;
		}

		MemoryTracker& operator=(MemoryTracker&& other) noexcept {
			if (this != &other) {
				value = other.value;
				other.value = 0;
			}
			return *this;
		}

		~MemoryTracker() noexcept {
			counter()--;
		}

		int getValue() const noexcept { return value; }
		bool operator<(const MemoryTracker& other) const noexcept { return value < other.value; }
		bool operator==(const MemoryTracker& other) const noexcept { return value == other.value; }

		static int getActiveCount() noexcept { return counter(); }
		static void resetCount() noexcept { counter() = 0; }
};


#endif