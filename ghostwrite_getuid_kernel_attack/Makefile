# always recompile the binaries for easier testing
.PHONY: exploit reader

all: exploit reader

exploit:
	gcc -march="rv64gv" -o exploit exploit.c

reader:
	gcc -march="rv64gv" -o reader reader.c

