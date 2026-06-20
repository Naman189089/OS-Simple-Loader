all:
	mkdir -p bin
	$(MAKE) -C test
	$(MAKE) -C loader
	$(MAKE) -C launcher
	@mv test/fib bin/fib

clean:
	$(MAKE) -C test clean
	$(MAKE) -C loader clean
	$(MAKE) -C launcher clean
	rm -f bin/launch bin/lib_simpleloader.so
