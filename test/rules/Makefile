# make: the rules as a library of this computer, for rules.py.
SRC := ../../src/rules/course.c ../../src/rules/skater.c ../../src/rules/pass.c host.c
../../build/map/rules.dylib: $(SRC) $(wildcard ../../src/rules/*.h) Makefile
	mkdir -p $(@D)
	cc -shared -fPIC -O1 -g -Wall -Wextra -I../../src/rules -o $@ $(SRC)
