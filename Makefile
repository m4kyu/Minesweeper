minesweeper: src/main.c  minesweeper.o  gui.o
	gcc src/main.c build/minesweeper.o  build/gui.o  -o bin/Minesweeper -lraylib -lGL -lm -lpthread -ldl -lrt -lX11


minesweeper.o: src/minesweeper.c
	gcc -c src/minesweeper.c -o build/minesweeper.o 



gui.o: src/gui.c 
	gcc -c src/gui.c -o build/gui.o



run:
	./bin/Minesweeper

clean:
	rm bin/Minesweeper
	rm build/*.o


