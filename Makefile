CC = gcc
CFLAGS = -O2 -Wall -pthread -Iinclude
LDFLAGS = -lm -lrt

SRC = src/engine.c src/main.c
TARGET = rsa_factor
TEST_SRC = src/engine.c tests/test_engine.c
TEST_TARGET = test_runner

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET) $(LDFLAGS)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

$(TEST_TARGET): $(TEST_SRC)
	$(CC) $(CFLAGS) $(TEST_SRC) -o $(TEST_TARGET) $(LDFLAGS)

clean:
	rm -f $(TARGET) $(TEST_TARGET) *.o output.txt log.txt

.PHONY: all test clean
