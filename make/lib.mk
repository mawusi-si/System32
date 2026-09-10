.POSIX:

lib/ctype.o: lib/ctype.c include/ctype.h

lib/string.o: lib/string.c include/string.h

lib/stdlib.o: lib/stdlib.c include/stdlib.h include/ctype.h

lib/core.o: lib/core.c include/mpx/serial.h include/mpx/device.h \
  include/mpx/vm.h include/memory.h include/string.h

LIB_OBJECTS=\
	lib/ctype.o\
	lib/string.o\
	lib/stdlib.o\
	lib/core.o
