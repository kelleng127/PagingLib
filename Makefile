CC = gcc
CFLAGS = -g -Wall -fPIC

all: libmyalloc.so

libmyalloc.so: allocator.c pages.c
	$(CC) $(CFLAGS) -shared $^ -o $@

clean:
	rm -f libmyalloc.so