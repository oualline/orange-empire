LIBS=-lwiringPi

SRCS= \
	acme.cpp        \
	all-off.cpp     \
	bell-diag.cpp   \
	demo-common.cpp \
	hw.cpp          \
	ir.cpp 		\
	long-demo.cpp   \
	master.cpp      \
	short-demo.cpp  \
	wind-demo.cpp   \
	conf.cpp

CFLAGS=-DRELAY_ACME -g -Wall -Wextra -std=c++2a \
    -I../../production/relay-test/ 

all: all-off acme master long-demo short-demo wind-demo bell-diag conf ir

ir: ir.cpp
	g++ $(CFLAGS) -DTEST -o ir ir.cpp -lpthread

CFLAGS=-DRELAY_ACME -g -Wall -Wextra -std=c++2a \
    -I../../production/relay-test/ 

all: all-off acme master bell-diag conf ir

ir: ir.cpp
	g++ $(CFLAGS) -DTEST -o ir ir.cpp -lpthread

conf: conf.o
	g++ $(CFLAGS) -o conf conf.o 

all-off:all-off.o relay.o gpio-relay.o
	g++ $(CFLAGS) -o all-off all-off.o relay.o gpio-relay.o ${LIBS}

BELL_OBJS=bell-diag.o relay.o  gpio-relay.o
bell-diag: $(BELL_OBJS)
	g++ $(CFLAGS) -o bell-diag $(BELL_OBJS) ${LIBS}

lcd-on:lcd-on.o  
	g++ $(CFLAGS) -o lcd-on lcd-on.o  
	sudo chown root lcd-on
	sudo chmod u+s lcd-on

lcd-off:lcd-off.o 
	g++ $(CFLAGS) -o lcd-off lcd-off.o 
	sudo chown root lcd-off
	sudo chmod u+s lcd-off

LONG_OBJS =long-demo.o relay.o hw.o common.o demo-common.o gpio-relay.o
long-demo: $(LONG_OBJS)
	g++ $(CFLAGS) -o long-demo $(LONG_OBJS) -lwiringPi
	sudo chown root long-demo
	sudo chmod u+s long-demo

SHORT_OBJS = short-demo.o relay.o hw.o common.o demo-common.o gpio-relay.o
short-demo: $(SHORT_OBJS)
	g++ $(CFLAGS) -o short-demo $(SHORT_OBJS) -lwiringPi
	sudo chown root short-demo
	sudo chmod u+s short-demo

WIND_OBJS =wind-demo.o relay.o hw.o common.o demo-common.o gpio-relay.o
wind-demo: $(WIND_OBJS)
	g++ $(CFLAGS) -o wind-demo $(WIND_OBJS) -lwiringPi
	sudo chown root wind-demo
	sudo chmod u+s wind-demo

MASTER_OBJS=master.o relay.o common.o gpio-relay.o
master: $(MASTER_OBJS)
	g++ $(CFLAGS) -o master $(MASTER_OBJS) -lwiringPi 
	sudo chown root master
	sudo chmod u+s master

DEMO_OBJS=demo.o relay.o common.o gpio-relay.o
demo: $(DEMO_OBJS)
	g++ $(CFLAGS) -o demo $(DEMO_OBJS) -lwiringPi -lpthread
	sudo chown root demo
	sudo chmod u+s demo

ACME_OBJS=acme.o relay.o common.o hw.o ir.o gpio-relay.o
acme: $(ACME_OBJS)
	g++ $(CFLAGS) -o acme $(ACME_OBJS) -lpthread ${LIBS}

ir.o: ir.cpp ir.h
	g++ $(CFLAGS) -c -o ir.o ir.cpp

acme.o: acme.cpp buttons.h ir.h
	g++ $(CFLAGS) -c acme.cpp

demo.o: demo.cpp buttons.h
	g++ $(CFLAGS) -c demo.cpp

relay.o: ../../production/relay-test/relay.cpp
	g++ $(CFLAGS) -c ../../production/relay-test/relay.cpp

gpio-relay.o: ../../production/relay-test/gpio-relay.cpp
	g++ $(CFLAGS) -c ../../production/relay-test/gpio-relay.cpp

DESTDIR=/home/garden/bin
install: acme master wind-demo short-demo long-demo setup.sh first.sh acme.conf vol_cmd.sh conf
	-sudo killall acme master wind-demo short-demo long-demo 
	sudo cp setup.sh first.sh acme master wind-demo short-demo long-demo vol_cmd.sh conf /home/garden/bin
	sudo chown root $(DESTDIR)/master
	sudo chmod u+s $(DESTDIR)/master
	sudo chown root $(DESTDIR)/long-demo
	sudo chmod u+s $(DESTDIR)/long-demo
	sudo chown root $(DESTDIR)/short-demo
	sudo chmod u+s $(DESTDIR)/short-demo
	sudo chown root $(DESTDIR)/wind-demo
	sudo chmod u+s $(DESTDIR)/wind-demo
	sudo cp acme.conf /home/garden
	sudo chown garden:garden /home/garden/acme.conf
	sudo cp -r cooked /home/garden
	sudo chown garden:garden /home/garden/cooked /home/garden/cooked/*
	sudo cp -r acme.sound /home/garden
	sudo chown garden:garden /home/garden/acme.sound /home/garden/acme.sound/*
	sudo cp bashrc /home/garden/.bashrc
	sudo chown garden:garden /home/garden/.bashrc

clean:
	rm -f *.o *.d all-off acme master long-demo short-demo wind-demo bell-diag conf ir
<<<<<<< HEAD
=======

relay.d: ../../production/relay-test/relay.cpp 
	g++ $(CFLAGS) -MM $*.cpp > $*.d

gpio-relay.d: ../../production/relay-test/gpio-relay.cpp 
	g++ $(CFLAGS) -MM $*.cpp > $*.d

%.d:%.cpp
	g++ $(CFLAGS) -MM $*.cpp > $*.d

%.o:%.cpp
	g++ -c $(CFLAGS) $*.cpp 


-include $(SRCS:.cpp=.d)
-include "relay.d"
-include "gpio-relay.d"
