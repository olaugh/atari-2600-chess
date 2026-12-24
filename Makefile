# make        the cartridge: asm/chess.df
# make uci    build/atarichess, the cartridge as a chess engine for PC programs (UCI)
# make test   the cartridge against the reference engine in C, move for move and node for node
CC ?= cc
CFLAGS = -O2 -w
SRC = $(wildcard asm/*.s asm/*.py) asm/tables.txt asm/book.txt

asm/chess.df: $(SRC)
	python3 asm/build.py

uci: asm/chess.df
	mkdir -p build
	cp asm/chess.df build/atarichess.df
	cp asm/chess.sym build/atarichess.sym
	$(CC) $(CFLAGS) -o build/atarichess asm/rom_uci.c

test: asm/chess.df
	mkdir -p build
	$(CC) $(CFLAGS) -o build/test test/test.c
	$(CC) $(CFLAGS) -o build/setup test/setup.c
	build/test 3 200 0
	build/setup 1 200

opponents:
	mkdir -p build
	for f in sargon microchess chekmo vchess; do $(CC) $(CFLAGS) -o build/$${f}_uci opponents/$${f}_uci.c || exit 1; done

.PHONY: uci test opponents
