HOST = http://localhost:8080

gdb:
	mkdir -p ./bin
	cc -Wall -Wextra -g -O0 -o ./bin/main main.c
	gdb ./bin/main

all:
	mkdir -p ./bin
	cc -Wall -Wextra -o ./bin/main main.c

run: all
	./bin/main

clean:
	rm -rf ./bin/**

get:
	curl --http0.9 $(HOST)

xxd:
	./bin/main | xxd
