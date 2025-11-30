.SUFFIXES:
.SECONDARY:
.PHONY: all clean

LDFLAGS=
LIBS=
CFLAGS=-Wall -Werror -g -std=c++20
BIN=stonkfish

all: $(BIN)

stonkfish: main.o board.o movegen.o move.o pieces.o eval.o
	g++ $(CFLAGS) $(LDFLAGS) -o $@ $^ $(LIBS)

%.o: %.cpp
	g++ $(CFLAGS) -o $@ -c $<

main.o: main.cpp board.h movegen.h move.h eval.h
board.o: board.cpp board.h move.h
movegen.o: movegen.cpp movegen.h pieces.h board.h move.h
move.o: move.cpp move.h board.h
pieces.o: pieces.cpp pieces.h board.h
eval.o: eval.cpp eval.h board.h movegen.h pieces.h

clean:
	rm -f $(BIN) *.o *~