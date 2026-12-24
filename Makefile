HOST = http://localhost:8080

FMT = clang-format
FMT_FLAGS = -i

combine:
	rm -f combined_files.txt
	@for file in $(wildcard *.c *.h); do \
		echo "=== $$file ===" >> combined_files.txt; \
		cat "$$file" >> combined_files.txt; \
		echo "" >> combined_files.txt; \
	done

gdb:
	mkdir -p ./bin
	cc -Wall -Wextra -Wshadow -g -O0 -o ./bin/main *.c
	gdb ./bin/main

format:
	$(FMT) $(FMT_FLAGS) $(wildcard *.c *.h)

all:
	mkdir -p ./bin
	cc -Wall -Wextra -Wshadow -o ./bin/main *.c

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
