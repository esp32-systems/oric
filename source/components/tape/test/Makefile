# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      Makefile
#       Purpose :   Tests the cassette.
#       Date :      25th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************

test: build/tapetest
	build/tapetest

build/tapetest: tapetest.c $(wildcard ../src/*.c ../include/*.h)
	mkdir -p build
	$(CC) -O2 -Wall -Werror -DRUNTIME -I../include -I../../../shared/systems/common/include -o $@ tapetest.c ../src/tape.c -lm

clean:
	rm -rf build

.PHONY: test clean
