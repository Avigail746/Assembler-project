run: preprocessor.o pass1.o pass2.o main.o
	gcc preprocessor.o pass1.o pass2.o main.o -o run
preprocessor.o: preprocessor.c preprocessor.h
	gcc -c -ansi -pedantic -Wall preprocessor.c -o preprocessor.o

pass1.o: pass1.c pass1.h structures.h
	gcc -c -ansi -pedantic -Wall pass1.c -o pass1.o

pass2.o: pass2.c pass2.h structures.h
	gcc -c -ansi -pedantic -Wall pass2.c -o pass2.o


