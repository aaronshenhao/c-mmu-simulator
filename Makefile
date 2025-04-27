EXE=translate

$(EXE): main.c queue.c page_table.c mmu.c tlb.c
	cc -DNDEBUG -O3 -Wall -o $(EXE) $^

debug: main.c queue.c page_table.c mmu.c tlb.c
	cc -g -O3 -Wall -o $(EXE) $^

clean:
	rm -f *.o translate

format:
	clang-format -style=file -i *.c
