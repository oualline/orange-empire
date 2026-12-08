PROGS= garden button_type button_avr button_test silent_switch status
PROGS_OBS=button_mcp ding

CXX=g++
CXXFLAGS=-std=c++17 -Wall -Wextra -ggdb 

all: $(PROGS) 

install: all
	sudo chmod 755 /home/garden/bin
	sudo cp $(PROGS) /home/garden/bin
	sudo cp garden.sh /home/garden/bin
	sudo chown root:root /home/garden/bin/garden
	#
	sudo chmod a+rx /home/garden/bin/garden
	sudo chmod ug+s /home/garden/bin/garden
	#
	#sudo chown garden:garden /home/garden/bin/button_mcp
	sudo chmod a+rx /home/garden/bin/garden
	#sudo chmod ug+s /home/garden/bin/button_mcp
	#
	sudo chown garden:input /home/garden/bin/button_avr
	sudo chmod a+rx /home/garden/bin/button_avr
	sudo chmod ug+s /home/garden/bin/button_avr

	sudo cp start.sh /home/garden/bin
	#
	echo "Do a make install-etc to install etc files"

install-etc:
	#sudo cp etc/garden /etc/init.d/
	#sudo update-rc.d garden defaults 88
	#sudo cp etc/button_mcp /etc/init.d/
	#sudo update-rc.d button_mcp defaults 87
	sudo cp udev/99-garden.rules /etc/udev/rules.d/

button_type: button_type.cpp device.h
	$(CXX) $(CXXFLAGS) -o button_type button_type.cpp

button_mcp: button_mcp.cpp device.h
	$(CXX) $(CXXFLAGS) -o button_mcp button_mcp.cpp -lusb-1.0

button_test: button_test.cpp device.h button.h
	$(CXX) $(CXXFLAGS) -o button_test button_test.cpp -lusb-1.0

button_avr: button_avr.cpp device.h button.h
	$(CXX) $(CXXFLAGS) -o button_avr button_avr.cpp -lusb-1.0

GARDEN_SRC=garden.cpp 			\
    ../relay-test/orig-relay.cpp	\
    ../relay-test/relay.cpp		\
    ../relay-test/gpio.cpp		\
    ../relay-test/saint-relay.cpp	\
    ../relay-test/status-shm.cpp	\

garden: garden.cpp $(GARDEN_SRC) ../relay-test/relay.h \
        ../relay-test/orig-relay.h \
        ../relay-test/saint-relay.h ../relay-test/status.h device.h button.h
	$(CXX) $(CXXFLAGS) -DRELAY_GARDEN -I../relay-test -o garden $(GARDEN_SRC) -lrt -lpthread -lgpiodcxx -lftdi1

# Status of the shared memory written by garden
status: ../relay-test/status.cpp ../relay-test/status.h ../relay-test/relay.h
	$(CXX) $(CXXFLAGS) -DRELAY_GARDEN -I../relay-test -o status ../relay-test/status.cpp

process-key: process-key.cpp
	$(CXX) $(CXXFLAGS) -o process-key process-key.cpp

silent_switch: silent_switch.cpp device.h ../relay-test/gpio.cpp ../relay-test/gpio.h
	$(CXX) $(CXXFLAGS) -I../relay-test -o silent_switch ../relay-test/gpio.cpp silent_switch.cpp -lgpiodcxx 

read-key: read-key.cpp
	$(CXX) $(CXXFLAGS) -o read-key read-key.cpp

ding: ding.cpp ../relay-test/gpio.cpp ../relay-test/gpio.h
	$(CXX) $(CXXFLAGS) -I../relay-test -o ding ../relay-test/gpio.cpp ding.cpp -lgpiodcxx

clean:
	rm -f $(PROGS) gcc_defs.h checkers.log

# ---- cppcheck ----
CPPCHECK_FLAGS=-DRELAY_GARDEN -I../relay-test
CPPCHECK_SRCS=$(GARDEN_SRC) button_type.cpp button_avr.cpp button_test.cpp \
	silent_switch.cpp ../relay-test/status.cpp
include ../../cppcheck.mk
