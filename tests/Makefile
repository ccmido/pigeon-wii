# PC tests: the real game code with a scripted controller and a fake screen,
# and the flap detector on real recordings.
# Run with the host gcc:  make -C tests
CC      := gcc
CFLAGS  := -std=gnu99 -Wall -Wextra -g -I../source -DREC_ROOT='"out/"'
GAME    := ../source/input.c ../source/record.c ../source/debug.c ../source/flap.c
HEADERS := $(wildcard ../source/*.h)

.PHONY: test clean
test: test_phase1 test_flap
	@rm -rf out && mkdir out
	./test_phase1
	./test_flap

test_phase1: test_phase1.c ../source/main.c $(GAME) $(HEADERS)
	$(CC) $(CFLAGS) -Dmain=game_main -c ../source/main.c -o main_test.o
	$(CC) $(CFLAGS) -o $@ test_phase1.c main_test.o $(GAME) -lm

test_flap: test_flap.c ../source/flap.c $(HEADERS)
	$(CC) $(CFLAGS) -o $@ test_flap.c ../source/flap.c -lm

clean:
	rm -rf out test_phase1 test_flap *.exe main_test.o
