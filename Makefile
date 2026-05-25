CC = gcc
CFLAGS = -Wall -Wextra -g

all: test

test: tests/test_main.c src/malloc.c
	$(CC) $(CFLAGS) tests/test_main.c src/malloc.c -o test

clean:
	rm -f test

run: test
	./test
