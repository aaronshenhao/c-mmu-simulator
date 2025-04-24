EXE=translate

$(EXE): main.c queue.c
	cc -DNDEBUG -O3 -Wall -o $(EXE) $^

debug: main.c queue.c
	cc -g -O3 -Wall -o $(EXE) $^

clean:
	rm -f *.o translate

format:
	clang-format -style=file -i *.c
