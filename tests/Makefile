# PC tests: the real game code with a scripted controller and a fake screen.
# Run with the host gcc:  make -C tests
CC      := gcc
CFLAGS  := -std=gnu99 -Wall -Wextra -g -I../source -DREC_ROOT='"out/"'
GAME    := ../source/main.c ../source/input.c ../source/record.c ../source/debug.c

.PHONY: test clean
test: test_phase1
	@rm -rf out && mkdir out
	./test_phase1

test_phase1: test_phase1.c $(GAME) $(wildcard ../source/*.h)
	$(CC) $(CFLAGS) -Dmain=game_main -c ../source/main.c -o main_test.o
	$(CC) $(CFLAGS) -o $@ test_phase1.c main_test.o $(filter-out ../source/main.c,$(GAME)) -lm

clean:
	rm -rf out test_phase1 test_phase1.exe main_test.o
