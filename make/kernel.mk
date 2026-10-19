.POSIX:

kernel/serial.o: kernel/serial.c include/mpx/io.h include/mpx/serial.h \
  include/mpx/device.h include/sys_req.h

kernel/rtc.o: kernel/rtc.c include/mpx/io.h include/mpx/interrupts.h \
  include/mpx/rtc.h

kernel/core-c.o: kernel/core-c.c include/mpx/gdt.h include/mpx/panic.h \
  include/mpx/interrupts.h include/mpx/io.h include/mpx/serial.h \
  include/mpx/device.h include/sys_req.h include/string.h \
  include/mpx/vm.h

kernel/pcb.o: kernel/pcb.c include/mpx/pcb.h include/memory.h \
  include/string.h

kernel/kmain.o: kernel/kmain.c include/mpx/gdt.h include/mpx/interrupts.h \
  include/mpx/serial.h include/mpx/device.h include/mpx/vm.h \
  include/sys_req.h include/string.h include/memory.h \
  include/command_handler.h

kernel/sys_call.o: kernel/sys_call.c include/mpx/pcb.h include/sys_req.h

KERNEL_OBJECTS=\
	kernel/core-asm.o\
	kernel/sys_call_isr.o\
	kernel/serial.o\
	kernel/rtc.o\
	kernel/core-c.o\
	kernel/pcb.o\
	kernel/sys_call.o\
	kernel/kmain.o
