#include <mpx/io.h>
#include <mpx/serial.h>
#include <sys_req.h>

enum uart_registers {
	RBR = 0,	// Receive Buffer
	THR = 0,	// Transmitter Holding
	DLL = 0,	// Divisor Latch LSB
	IER = 1,	// Interrupt Enable
	DLM = 1,	// Divisor Latch MSB
	IIR = 2,	// Interrupt Identification
	FCR = 2,	// FIFO Control
	LCR = 3,	// Line Control
	MCR = 4,	// Modem Control
	LSR = 5,	// Line Status
	MSR = 6,	// Modem Status
	SCR = 7,	// Scratch
};

//tracks weather or not the 4 supp. serial ports have been initialized.
//entry of 1 means the corrisponding port is ready, 0 means not ready
static int initialized[4] = { 0 };

//convert serial device into initalized array index
static int serial_devno(device dev)
{
	switch (dev) {
	case COM1: return 0;
	case COM2: return 1;
	case COM3: return 2;
	case COM4: return 3;
	}
	return -1;
}

//configure serial port to communicate at 9600 baud, 
//8 bits, no parity, one stop bit
int serial_init(device dev)
{
	int dno = serial_devno(dev);
	if (dno == -1) {
		return -1;
	}
	outb(dev + IER, 0x00);	//disable interrupts
	outb(dev + LCR, 0x80);	//set line control register
	outb(dev + DLL, 115200 / 9600);	//set bsd least sig bit
	outb(dev + DLM, 0x00);	//brd most significant bit
	outb(dev + LCR, 0x03);	//lock divisor; 8bits, no parity, one stop
	outb(dev + FCR, 0xC7);	//enable fifo, clear, 14byte threshold
	outb(dev + MCR, 0x0B);	//enable interrupts, rts/dsr set
	(void)inb(dev);		//read bit to reset port
	initialized[dno] = 1;
	return 0;
}

//write a squence of characters to the serial port.
int serial_out(device dev, const char *buffer, size_t len)
{
	int dno = serial_devno(dev);

	//reject invalid and uninitialized devices
	if (dno == -1 || initialized[dno] == 0) {
		return -1;
	}
	//send each character in the buffer to the serial port
	for (size_t i = 0; i < len; i++) {
		outb(dev, buffer[i]);
	}
	return (int)len;
}

//read a set of letters to the serial port. the function will return whenever enter, backspace, or delete is used
//the function will also echo the characters back to the serial port while they are created
int serial_poll(device dev, char *buffer, size_t len)
{
        int dno = serial_devno(dev);
		//the device must be valid and initialized before it is read
        if (dno == -1 || initialized[dno] == 0) {
                return -1;
        }
		//valid destination buffer is required
        if (buffer == NULL) {
                return -2;
        }
		//buffer needs room for a null terminator
        if (len == 0) {
                return -3;
        }

        size_t count = 0;

		//saves final position in buffer for null term.
        while (count < len -1) {
				
				//waits for a character to be available in the receive buffer
                while ((inb(dev + LSR) & 0x01) == 0) {
                }

				//reads the character from the receive buffer
                unsigned char c = inb(dev + RBR);

                //carriage return or line feed
				if (c == '\r' || c == '\n') {
                        buffer[count] = '\0';
                        return (int)count;
                }

                //backspace or delete
				if (c == '\b' || c == 127) {
					if (count > 0) {

						//removes last character from buffer
						count--;
						//move backwards, overwrite with space, move backwards again 
						//to erase the character from the screen
                        outb(dev + THR, '\b');
                        outb(dev + THR, ' ');
						outb(dev + THR, '\b');
                }
				continue;
        }

		//escape sequence [arrow keys]
		if (c == 27) {
			while ((inb(dev + LSR) & 0x01) == 0) {
			}

			unsigned char second = inb(dev + RBR);

			if (second == '[') {
				while ((inb(dev + LSR) & 0x01) == 0) {
				}

				//discard arrow direction byte
				(void)inb(dev + RBR);
			}
			continue;
		}

		/* includes letters, digits, puncuation, and space */
		if (c >= 32 && c <= 126) {
			buffer[count++] = (char)c;
			outb(dev + THR, c);
		}
	}
		//terminate the completed input with a null character.
        buffer[count] = '\0';
        return (int)count;
}
