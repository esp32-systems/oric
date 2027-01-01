# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      Makefile
#       Purpose :   Tests the disk controller.
#       Date :      25th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************

test: build/fdctest
	build/fdctest

build/fdctest: fdctest.c $(wildcard ../src/*.c ../include/*.h)
	mkdir -p build
	$(CC) -O2 -Wall -Werror -DRUNTIME -I../include -I../../../shared/systems/common/include -o $@ fdctest.c ../src/wd1793.c -lm

clean:
	rm -rf build

.PHONY: test clean
