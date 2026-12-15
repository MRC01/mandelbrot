# FILE: makefile
#
# Builds the mandelbrot program

TARG = mandelbrot
SHELL = /bin/bash
CC = cc -O3 -c
LD = cc -o $@

all: $(TARG)

clean:
	rm -f *.o
	rm -f $(TARG)

graphics.o: graphics.c graphics.h
	$(CC) graphics.c

mandelbrot.o: mandelbrot.c
	$(CC) mandelbrot.c

mandelbrot: mandelbrot.o graphics.o
	$(LD) mandelbrot.o graphics.o $(shell sdl2-config --cflags --libs) -lm -lpthread
	strip mandelbrot
