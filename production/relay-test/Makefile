CXX=g++
CXXFLAGS=-std=c++17 -Wall -Wextra -ggdb -DRELAY_ACME

#OBJS=relay-test.o orig-relay.o saint-relay.o relay.o
OBJS=relay-test.o orig-relay.o relay.o

all: relay-test

install:
	@echo "Nothing to install"

#relay-test: $(OBJS)
#	$(CXX) -ggdb -o relay-test $(OBJS) -lftdi1
relay-test: $(OBJS)
	$(CXX) -ggdb -o relay-test $(OBJS) 

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $<

%.d: %.cpp
	@$(CC) -M $(CFLAGS) $(CPPFLAGS) -MQ '$*.o' $< > $@

D_FILES=$(OBJS:%.o=%.d)
-include $(D_FILES)

clean:
	rm relay-test *.o *.d
