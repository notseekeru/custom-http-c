HOST = http://localhost:8900

CC = cc
CFLAGS = -Wall -Wextra -Wshadow -Iinclude
SRCS = $(wildcard src/*.c)
HDRS = $(wildcard include/*.h)

FMT = clang-format
FMT_FLAGS = -i

combine:
	rm -f combined_files.txt
	@for file in $(SRCS) $(HDRS); do \
		echo "=== $$file ===" >> combined_files.txt; \
		cat "$$file" >> combined_files.txt; \
		echo "" >> combined_files.txt; \
	done

gdb:
	mkdir -p ./bin
	$(CC) $(CFLAGS) -g -O0 -o ./bin/main $(SRCS)
	gdb ./bin/main

format:
	$(FMT) $(FMT_FLAGS) $(SRCS) $(HDRS)

all:
	mkdir -p ./bin
	$(CC) $(CFLAGS) -o ./bin/main $(SRCS)

run: all
	./bin/main

clean:
	rm -rf ./bin/*

xxd:
	./bin/main | xxd

get:
	curl -i $(HOST)

post:
	curl -i -X POST $(HOST)/file.txt -d "Hello, World!"
