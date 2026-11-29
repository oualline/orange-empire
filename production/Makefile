DIRS=signal-prog keep power
DIRS_REMOVED=usb_mon

all:
	@for i in $(DIRS); do echo "==== $$i";(cd $$i;make all);done
	cd relay-test; make -f Makefile.garden

clean:
	@for i in $(DIRS); do echo "==== $$i";(cd $$i;make clean);done
	cd relay-test; make -f Makefile.garden clean

install:
	@for i in $(DIRS); do echo "==== $$i";(cd $$i;make install);done
	cd relay-test; make -f Makefile.garden install
