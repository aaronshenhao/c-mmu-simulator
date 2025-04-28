EXE=translate
FILES=main.c queue.c page_table.c mmu.c tlb.c 

$(EXE): $(FILES)
	cc -DNDEBUG -O3 -Wall -o $(EXE) $^

debug: $(FILES)
	cc -g -O3 -Wall -o $(EXE) $^

clean:
	rm -f *.o translate

format:
	clang-format -style=file -i *.c
