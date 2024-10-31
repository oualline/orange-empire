DIRS=signal-prog keep power relay-test
DIRS_REMOVED=usb_mon

all:
	@for i in $(DIRS); do echo "==== $$i";(cd $$i;make all);done

clean:
	@for i in $(DIRS); do echo "==== $$i";(cd $$i;make clean);done

install:
	@for i in $(DIRS); do echo "==== $$i";(cd $$i;make install);done
