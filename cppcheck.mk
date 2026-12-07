# Common cppcheck support for all programs.
#
# Include this at the END of a Makefile (so its rules don't become the
# default target), after setting:
#
#   CPPCHECK_SRCS      Source files to check (required)
#   CPPCHECK_FLAGS     Extra -D / -I options for this program
#   CPPCHECK_LANG      c++ (default) or c
#   CPPCHECK_STD       Standard given to cppcheck (default c++17)
#   CPPCHECK_GCC_STD   Standard given to the compiler (default $(CPPCHECK_STD))
#   CPPCHECK_CC        Compiler whose defines / include paths are used
#                      (default g++)
#   CPPCHECK_CC_FLAGS  Extra compiler options that change the predefined
#                      macros (e.g. -mmcu=atmega32u4)
#   CPPCHECK_LIBS      cppcheck --library options
#                      (default --library=std --library=posix)
#
# "make cppcheck" first creates gcc_defs.h, which holds every macro the
# compiler predefines (g++ -dM -E), and has cppcheck include it so the
# analysis sees the same configuration the compiler does.

CPPCHECK_CC   ?= g++
CPPCHECK_LANG ?= c++
CPPCHECK_STD  ?= c++17
CPPCHECK_GCC_STD ?= $(CPPCHECK_STD)

# System headers (libstdc++, glibc) are NOT given to cppcheck: it can't
# parse modern libstdc++ (syntaxError in <type_traits>).  Its built-in
# library configurations describe the standard and POSIX APIs instead.
CPPCHECK_LIBS ?= --library=std --library=posix

CPPCHECK=cppcheck --enable=all --inconclusive \
		--language=$(CPPCHECK_LANG) --std=$(CPPCHECK_STD) \
		--inline-suppr \
		--include=gcc_defs.h \
		--max-configs=1 \
		$(CPPCHECK_LIBS) \
		--suppress=missingIncludeSystem \
		--checkers-report=checkers.log \
		--template=gcc -v

gcc_defs.h:
	$(CPPCHECK_CC) $(CPPCHECK_CC_FLAGS) -std=$(CPPCHECK_GCC_STD) \
	    -dM -E -x $(CPPCHECK_LANG) /dev/null > gcc_defs.h

cppcheck: gcc_defs.h
	$(CPPCHECK) $(CPPCHECK_FLAGS) $(CPPCHECK_SRCS)

cppcheck-clean:
	rm -f gcc_defs.h checkers.log

.PHONY: cppcheck cppcheck-clean
