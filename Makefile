HOST = http://localhost:8080

gdb:
	mkdir -p ./bin
	cc -Wall -Wextra -Wshadow -g -O0 -o ./bin/main main.c
	gdb ./bin/main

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
