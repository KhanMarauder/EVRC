.PHONY: all

all:
	@g++ src/main.cpp -o evrc -g -fsanitize=address -O0 -lasan
