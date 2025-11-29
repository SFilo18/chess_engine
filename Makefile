.SUFFIXES:
.SECONDARY:
.PHONY: all clean

LDFLAGS=
LIBS=
CFLAGS=-Wall -Werror -g -std=c++20
BIN=stonkfish

all: $(BIN)

stonkfish: main.o board.o movegen.o
	g++ $(CFLAGS) $(LDFLAGS) -o $@ $^ $(LIBS)

%.o: %.cpp
	g++ $(CFLAGS) -o $@ -c $<

main.o: main.cpp board.h movegen.h
board.o: board.cpp board.h
movegen.o: movegen.cpp movegen.h	

clean:
	rm -f $(BIN) *.o *~