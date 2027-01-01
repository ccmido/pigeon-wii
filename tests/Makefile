# PC tests: the real game code with a scripted controller and a fake screen,
# and the flap detector and the flight on real recordings.
# Run with the host gcc:  make -C tests
CC      := gcc
CFLAGS  := -std=gnu99 -Wall -Wextra -g -I../source -DREC_ROOT='"out/"'
GAME    := ../source/input.c ../source/record.c ../source/debug.c ../source/flap.c \
           ../source/pigeon.c ../source/world.c ../source/camera.c \
           ../source/ground.c
HEADERS := $(wildcard ../source/*.h)

.PHONY: test clean
test: test_phase1 test_flap test_pigeon test_camera test_ground
	@rm -rf out && mkdir out
	./test_phase1
	./test_flap
	./test_pigeon
	./test_camera
	./test_ground

test_phase1: test_phase1.c ../source/main.c $(GAME) $(HEADERS)
	$(CC) $(CFLAGS) -Dmain=game_main -c ../source/main.c -o main_test.o
	$(CC) $(CFLAGS) -o $@ test_phase1.c main_test.o $(GAME) -lm

FLIGHT  := ../source/flap.c ../source/pigeon.c ../source/world.c \
           ../source/camera.c ../source/ground.c ../source/input.c
test_flap test_pigeon test_camera test_ground: %: %.c $(FLIGHT) $(HEADERS)
	$(CC) $(CFLAGS) -o $@ $< $(FLIGHT) -lm

clean:
	rm -rf out test_phase1 test_flap test_pigeon test_camera test_ground *.exe main_test.o
