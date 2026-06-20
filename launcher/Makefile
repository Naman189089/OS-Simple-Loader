all:

	mkdir -p ../bin
	gcc launch.c -m32 -I../loader  -L../bin -l_simpleloader  -o ../bin/launch

clean:
	rm -f ../bin/launch launch.o