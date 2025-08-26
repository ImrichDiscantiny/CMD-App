shell:	
	gcc -c script.c
	ar rcs mylib.a script.o
	gcc -I . -c shell.c 
	gcc -o $@ shell.o mylib.a

.PHONY: clean

clean:
	rm -f *.o shell
	rm -f shell
