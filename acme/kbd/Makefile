all: kbd

kbd: kbd.cpp ../acme/device.h
	g++ -ggdb -Wall -Wextra -I../acme -o kbd kbd.cpp

clean:
	rm kbd
