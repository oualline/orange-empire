all: kbd

kbd: kbd.cpp ../acme/device.h
	g++ -ggdb -Wall -Wextra -I../acme -o kbd kbd.cpp

clean:
	rm -f kbd gcc_defs.h checkers.log

# ---- cppcheck ----
CPPCHECK_FLAGS=-I../acme
CPPCHECK_SRCS=kbd.cpp
include ../../cppcheck.mk
