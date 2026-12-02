# Mawusi added R6

My part of R6 was the serial driver setup and data transfer.

I added a Device Control Block (DCB) for each COM port. It keeps track of whether the port is open, an event flag, the current status (idle, reading, or writing), the read and write buffers with their counts, and a 64 byte ring buffer for input that comes in when nobody is reading.

`serial_open(dev, speed)` checks the speed and that the port isn't already open, resets the DCB, installs the serial interrupt handler, sets the baud rate and 8N1 line settings, and turns on the port's interrupts in the PIC and the UART.

`serial_close(dev)` marks the port closed and turns its interrupts back off.

`serial_read(dev, buf, len)` takes whatever is in the ring buffer and copies it over until the buffer fills or it hits Enter. If that isn't enough, the input interrupt finishes the read.

`serial_write(dev, buf, len)` sends the first character and turns on write interrupts so the output interrupt can send the rest.

All four return the error codes from the slides. The old polling functions are still there since the system uses them until the driver is hooked into kmain.

`serial_open` points at Jake's `serial_isr`, which isn't in yet, so for now it's a weak placeholder that lets the build go through.
