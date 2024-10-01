CXX=g++
# Acme
DEFINE=RELAY_ACME
LIBS=-lwiringPi
RELAY_OBJS=gpio-relay.o

# Garden / TBD

CXXFLAGS=-std=c++17 -Wall -Wextra -ggdb -D$(DEFINE)

OBJS=relay-test.o $(RELAY_OBJS) relay.o 

all: relay-test gpio-test

gpio-test: gpio-test.cpp
	$(CXX) -ggdb -o gpio-test gpio-test.cpp -lwiringPi

install:
	@echo "Nothing to install"

#relay-test: $(OBJS)
#	$(CXX) -ggdb -o relay-test $(OBJS) -lftdi1
relay-test: $(OBJS)
	$(CXX) -ggdb -o relay-test $(OBJS) $(LIBS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $<

%.d: %.cpp
	@$(CC) -M $(CFLAGS) $(CPPFLAGS) -MQ '$*.o' $< > $@

D_FILES=$(OBJS:%.o=%.d)
-include $(D_FILES)

clean:
	rm relay-test *.o *.d
