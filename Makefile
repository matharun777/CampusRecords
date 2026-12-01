CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -pedantic -O2 -Iinclude
SRC     = src/student.c src/dlist.c src/hashtable.c src/avl.c src/algos.c src/graph.c src/records.c

ifeq ($(OS),Windows_NT)
  EXE = .exe
endif

all: campus$(EXE)

campus$(EXE): $(SRC) src/main.c include/*.h
	$(CC) $(CFLAGS) -o $@ $(SRC) src/main.c

test_runner$(EXE): $(SRC) tests/test_main.c include/*.h
	$(CC) $(CFLAGS) -g -o $@ $(SRC) tests/test_main.c

run: campus$(EXE)
	./campus$(EXE)

test: test_runner$(EXE)
	./test_runner$(EXE)

# checks for memory leaks (Linux / WSL only)
memcheck: test_runner$(EXE)
	valgrind --leak-check=full --error-exitcode=1 ./test_runner$(EXE)

clean:
	rm -f campus campus.exe test_runner test_runner.exe data/students.dat data/export.csv

.PHONY: all run test memcheck clean
