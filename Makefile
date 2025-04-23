EXE=translate

$(EXE): main.c
	cc -DNDEBUG -O3 -Wall -o $(EXE) $<

debug: main.c
	cc -O3 -Wall -o $(EXE) $<

clean:
	rm -f *.o translate

format:
	clang-format -style=file -i *.c
