.POSIX:

kernel/serial.o: kernel/serial.c include/mpx/interrupts.h include/mpx/io.h \
  include/mpx/serial.h \
  include/mpx/device.h include/sys_req.h

kernel/heap.o: kernel/heap.c include/mpx/heap.h include/mpx/vm.h

kernel/rtc.o: kernel/rtc.c include/mpx/io.h include/mpx/interrupts.h \
  include/mpx/rtc.h

kernel/sys_call.o: kernel/sys_call.c include/mpx/pcb.h include/sys_req.h \
  include/mpx/device.h

kernel/core-c.o: kernel/core-c.c include/mpx/gdt.h include/mpx/panic.h \
  include/mpx/interrupts.h include/mpx/io.h include/mpx/serial.h \
  include/mpx/device.h include/sys_req.h include/string.h \
  include/mpx/vm.h

kernel/pcb.o: kernel/pcb.c include/mpx/pcb.h include/memory.h \
  include/string.h

kernel/kmain.o: kernel/kmain.c include/mpx/gdt.h include/mpx/interrupts.h \
  include/mpx/serial.h include/mpx/device.h include/mpx/vm.h \
  include/sys_req.h include/string.h include/memory.h \
  include/command_handler.h include/mpx/pcb.h include/processes.h \
  include/mpx/heap.h

KERNEL_OBJECTS=\
	kernel/core-asm.o\
	kernel/sys_call_isr.o\
  kernel/serial_isr.o\
	kernel/serial.o\
	kernel/heap.o\
	kernel/rtc.o\
	kernel/sys_call.o\
	kernel/core-c.o\
	kernel/pcb.o\
	kernel/kmain.o
