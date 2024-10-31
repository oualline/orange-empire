CXXFLAGS=-Wall -Wextra -ggdb
PROGS=mcp-test mcp-button

all: $(PROGS)

clear:
	rm $(PROGS)

mcp-test: mcp-test.cpp
	$(CXX) $(CXXFLAGS) -o mcp-test mcp-test.cpp -lrt -lpthread -ludev -lusb-1.0
	cp mcp-test /tmp
	chmod a+x /tmp/mcp-test

mcp-button: mcp-button.cpp
	$(CXX) $(CXXFLAGS) -o mcp-button mcp-button.cpp -lrt -lpthread -ludev -lusb-1.0
	cp mcp-button /tmp
	chmod a+x /tmp/mcp-button

clean:
	rm -f $(PROGS)
