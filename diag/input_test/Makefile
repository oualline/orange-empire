all: input_test

HEADER=../../production/signal-prog/

input_test: input_test.cpp
	g++ -g -Wall -Wextra -I${HEADER} -o input_test input_test.cpp 

clean: 
	rm -f input_test

install:
	sudo chmod 755 /home/garden/bin
	sudo cp input_test /home/garden/bin
	sudo chown garden:garden /home/garden/bin/input_test
