CFLAGS = -std=gnu99 -Wall -Wextra -Werror -fPIC -Iinclude

all: build/libimpl1.so build/libimpl2.so prog1 prog2

build/libimpl1.so: src/impl1.c include/contract.h
	mkdir -p build
	gcc $(CFLAGS) -shared -o $@ src/impl1.c

build/libimpl2.so: src/impl2.c include/contract.h
	mkdir -p build
	gcc $(CFLAGS) -shared -o $@ src/impl2.c

prog1: src/prog1.c src/utils.c include/utils.h include/contract.h build/libimpl1.so
	gcc $(CFLAGS) -o $@ src/prog1.c src/utils.c -Lbuild -limpl1 -Wl,-rpath,'$$ORIGIN/build'

prog2: src/prog2.c src/utils.c include/utils.h include/contract.h build/libimpl1.so build/libimpl2.so
	gcc $(CFLAGS) -o $@ src/prog2.c src/utils.c -ldl

clean:
	rm -f prog1 prog2
	rm -rf build