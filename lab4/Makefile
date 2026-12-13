CFLAGS = -std=gnu99 -Wall -Wextra -Werror -fPIC -Iinclude

all: build/libimpl1.so build/libimpl2.so build/prog1 build/prog2

build/libimpl1.so: src/impl1.c include/contract.h
	mkdir -p build
	gcc $(CFLAGS) -shared -o $@ src/impl1.c

build/libimpl2.so: src/impl2.c include/contract.h
	mkdir -p build
	gcc $(CFLAGS) -shared -o $@ src/impl2.c

build/prog1: src/prog1.c src/utils.c include/utils.h include/contract.h build/libimpl1.so
	mkdir -p build
	gcc $(CFLAGS) -o $@ src/prog1.c src/utils.c -Lbuild -limpl1 -Wl,-rpath,.

build/prog2: src/prog2.c src/utils.c include/utils.h include/contract.h build/libimpl1.so build/libimpl2.so
	mkdir -p build
	gcc $(CFLAGS) -o $@ src/prog2.c src/utils.c -ldl

clean:
	rm -rf build