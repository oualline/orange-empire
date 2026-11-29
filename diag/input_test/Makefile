HEADER=../../production/signal-prog/

CPPCHECK=cppcheck --enable=all --inconclusive \
		--language=c++ --std=c++20 \
		--include=gcc_defs.h \
		--max-configs=1 \
		-I/usr/include/c++/14 \
		-I/usr/include/aarch64-linux-gnu/c++/14 \
		-I/usr/include/c++/14/backward \
		-I/usr/lib/gcc/aarch64-linux-gnu/14/include \
		-I/usr/local/include \
		-I/usr/include/aarch64-linux-gnu \
		-I/usr/include \
		-I$(HEADER) \
		--checkers-report=checkers.log
	--template=gcc -v 

all: input_test

input_test: input_test.cpp
	g++ -g -Wall -Wextra -I${HEADER} -o input_test input_test.cpp 

gcc_defs.h:
	g++ -dM -E -x c++ /dev/null > gcc_defs.h

cppcheck: gcc_defs.h
	$(CPPCHECK) -I$(HEADER) input_test.cpp

clean: 
	rm -f input_test gcc_defs.h

install:
	sudo chmod 755 /home/garden/bin
	sudo cp input_test /home/garden/bin
	sudo chown garden:garden /home/garden/bin/input_test

