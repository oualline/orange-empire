HEADER=../../production/signal-prog/

all: input_test

input_test: input_test.cpp
	g++ -g -Wall -Wextra -I${HEADER} -o input_test input_test.cpp 

clean: 
	rm -f input_test gcc_defs.h checkers.log

install:
	sudo chmod 755 /home/garden/bin
	sudo cp input_test /home/garden/bin
	sudo chown garden:garden /home/garden/bin/input_test

# ---- cppcheck ----
CPPCHECK_STD=c++20
CPPCHECK_FLAGS=-I$(HEADER)
CPPCHECK_SRCS=input_test.cpp
include ../../cppcheck.mk
