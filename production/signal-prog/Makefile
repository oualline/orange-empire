PROGS= garden button_type button_avr button_test silent_switch status
PROGS_OBS=button_mcp ding

CXX=g++
CXXFLAGS=-std=c++17 -Wall -Wextra -ggdb 

# RELAY_GARDEN and the relay-test headers are used for every object so
# the shared objects (gpio.o) are built the same way for every program.
CPPFLAGS=-DRELAY_GARDEN -I../relay-test

# Write a .d file next to each .o listing the headers it uses
DEPFLAGS=-MMD -MP

# Sources in ../relay-test are compiled into objects in this directory
vpath %.cpp ../relay-test

#------------------------------------------------------------------
# Sources and libraries for each program
#------------------------------------------------------------------
GARDEN_SRC=garden.cpp 			\
    ../relay-test/orig-relay.cpp	\
    ../relay-test/relay.cpp		\
    ../relay-test/gpio.cpp		\
    ../relay-test/saint-relay.cpp	\
    ../relay-test/status-shm.cpp

GARDEN_LIBS=-lrt -lpthread -lgpiodcxx -lftdi1

# Status of the shared memory written by garden
STATUS_SRC=../relay-test/status.cpp

SILENT_SWITCH_SRC=silent_switch.cpp ../relay-test/gpio.cpp
DING_SRC=ding.cpp ../relay-test/gpio.cpp

USB_LIBS=-lusb-1.0

# Objects are built here, so drop the directory from the source names
GARDEN_OBJS=$(notdir $(GARDEN_SRC:.cpp=.o))
STATUS_OBJS=$(notdir $(STATUS_SRC:.cpp=.o))
SILENT_SWITCH_OBJS=$(notdir $(SILENT_SWITCH_SRC:.cpp=.o))
DING_OBJS=$(notdir $(DING_SRC:.cpp=.o))

ALL_OBJS=$(sort $(GARDEN_OBJS) $(STATUS_OBJS) $(SILENT_SWITCH_OBJS) $(DING_OBJS) \
	button_type.o button_test.o button_avr.o button_mcp.o)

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

#------------------------------------------------------------------
# Link
#------------------------------------------------------------------
garden: $(GARDEN_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ $(GARDEN_LIBS)

status: $(STATUS_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

silent_switch: $(SILENT_SWITCH_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ -lgpiodcxx

button_type: button_type.o
	$(CXX) $(CXXFLAGS) -o $@ $^

button_test: button_test.o
	$(CXX) $(CXXFLAGS) -o $@ $^ $(USB_LIBS)

button_avr: button_avr.o
	$(CXX) $(CXXFLAGS) -o $@ $^ $(USB_LIBS)

# Obsolete
button_mcp: button_mcp.o
	$(CXX) $(CXXFLAGS) -o $@ $^ $(USB_LIBS)

# Obsolete -- do NOT run on the garden Pi (drives the silent switch pin)
ding: $(DING_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^ -lgpiodcxx

#------------------------------------------------------------------
# Compile (also writes the .d dependency file)
#------------------------------------------------------------------
%.o: %.cpp
	$(CXX) $(CXXFLAGS) $(CPPFLAGS) $(DEPFLAGS) -c -o $@ $<

# Header dependencies from the last compile (missing on a clean tree)
-include $(ALL_OBJS:.o=.d)

clean:
	rm -f $(PROGS) $(PROGS_OBS) *.o *.d gcc_defs.h checkers.log

.PHONY: all install install-etc clean

# ---- cppcheck ----
CPPCHECK_FLAGS=-DRELAY_GARDEN -I../relay-test
CPPCHECK_SRCS=$(GARDEN_SRC) $(STATUS_SRC) button_type.cpp button_avr.cpp \
	button_test.cpp silent_switch.cpp
include ../../cppcheck.mk
