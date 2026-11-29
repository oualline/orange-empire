# Make all the programs
SUBDIRS= diag scripts production
SUBDIRS_REMOVED=giant/giant acme/acme 

all:
	for i in $(SUBDIRS); do (cd $$i;make all); done

install:
	for i in $(SUBDIRS); do (cd $$i;make install); done

clean:
	for i in $(SUBDIRS); do (cd $$i;make clean); done

cppcheck:
	for i in $(SUBDIRS); do (cd $$i;make cppcheck); done
