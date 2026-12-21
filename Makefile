CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Wpedantic -O2
DEBUGFLAGS = -std=c++17 -Wall -Wextra -Wpedantic -g -O0

SRCS = main.cpp tests.cpp benchmark.cpp menu.cpp
HEADERS = $(wildcard *.hpp)
OBJS = $(SRCS:.cpp=.o)
TARGET = lab2

.PHONY: all run test bench valgrind clean rebuild

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

%.o: %.cpp $(HEADERS)
	$(CXX) $(CXXFLAGS) -c $< -o $@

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
	rm -f $(OBJS) $(TARGET) $(TARGET)_dbg

rebuild: clean all