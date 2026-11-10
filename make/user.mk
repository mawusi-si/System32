.POSIX:

user/command_handler.o: user/command_handler.c include/mpx/device.h \
  include/mpx/rtc.h include/mpx/pcb.h include/mpx/heap.h \
  include/string.h include/sys_req.h include/processes.h include/alarm.h \
  include/command_handler.h

user/core.o: user/core.c include/string.h include/mpx/serial.h \
  include/mpx/device.h include/processes.h include/sys_req.h

user/alarm.o: user/alarm.c include/alarm.h include/mpx/pcb.h \
  include/mpx/rtc.h include/mpx/device.h include/string.h \
  include/sys_req.h

USER_OBJECTS=\
	user/command_handler.o\
	user/core.o\
	user/alarm.o
