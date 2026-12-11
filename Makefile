HOST = http://localhost:8080

FMT = clang-format
FMT_FLAGS = -i --style="{BasedOnStyle: LLVM, IndentWidth: 4, TabWidth: 4, UseTab: Never, ColumnLimit: 0, DeriveLineEnding: true, SortIncludes: false}"

gdb:
	mkdir -p ./bin
	cc -Wall -Wextra -Wshadow -g -O0 -o ./bin/main main.c
	gdb ./bin/main

format:
	$(FMT) $(FMT_FLAGS) $(wildcard *.c *.h)

all:
	mkdir -p ./bin
	cc -Wall -Wextra -Wshadow -o ./bin/main main.c

run: all
	./bin/main

clean:
	rm -rf ./bin/**

xxd:
	./bin/main | xxd

get:
	curl --http0.9 $(HOST)

post:
	curl -X POST $(HOST) -d "Hello, World!"
