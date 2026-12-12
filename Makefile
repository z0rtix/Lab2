CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2
DEBUGFLAGS = -std=c++17 -Wall -Wextra -g -O0
SRCS = main.cpp tests.cpp benchmark.cpp menu.cpp
HEADERS = $(wildcard *.hpp)

TARGET = lab2

all: $(TARGET)

$(TARGET): $(SRCS) $(HEADERS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

test: $(TARGET)
	./$(TARGET) --test

bench: $(TARGET)
	./$(TARGET) --bench

valgrind: $(SRCS) $(HEADERS)
	$(CXX) $(DEBUGFLAGS) $(SRCS) -o $(TARGET)_dbg
	valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes --error-exitcode=1 ./$(TARGET)_dbg --test

clean:
	rm -f $(TARGET) $(TARGET)_dbg