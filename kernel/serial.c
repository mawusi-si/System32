#include <mpx/io.h>
#include <mpx/serial.h>
#include <sys_req.h>

enum uart_registers {
	RBR = 0, THR = 0, DLL = 0, IER = 1, DLM = 1, IIR = 2,
	FCR = 2, LCR = 3, MCR = 4, LSR = 5, MSR = 6, SCR = 7,
};

static int initialized[4] = { 0 };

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

int serial_init(device dev)
{
	int dno = serial_devno(dev);
	if (dno == -1) { return -1; }
	outb(dev + IER, 0x00);
	outb(dev + LCR, 0x80);
	outb(dev + DLL, 115200 / 9600);
	outb(dev + DLM, 0x00);
	outb(dev + LCR, 0x03);
	outb(dev + FCR, 0xC7);
	outb(dev + MCR, 0x0B);
	(void)inb(dev);
	initialized[dno] = 1;
	return 0;
}

int serial_out(device dev, const char *buffer, size_t len)
{
	int dno = serial_devno(dev);
	if (dno == -1 || initialized[dno] == 0) { return -1; }
	for (size_t i = 0; i < len; i++) {
		outb(dev, buffer[i]);
	}
	return (int)len;
}

/* ===================== R1: serial_poll ===================== */

/* Block until one byte is available on the UART, then return it. */
static unsigned char serial_read_byte(device dev)
{
	while ((inb(dev + LSR) & 0x01) == 0) {
		;
	}
	return inb(dev);
}

/* Move the terminal cursor left n times. */
static void cursor_left(device dev, size_t n)
{
	for (size_t i = 0; i < n; i++) {
		serial_out(dev, "\b", 1);
	}
}

/*
 * Redraw the tail of the line after an edit, then park the cursor back at
 * `pos`. `erase` is the number of trailing blanks needed to wipe characters
 * that the edit removed from the end of the line.
 */
static void redraw(device dev, const char *buffer, size_t pos, size_t count,
		   size_t erase)
{
	serial_out(dev, buffer + pos, count - pos);
	for (size_t i = 0; i < erase; i++) {
		serial_out(dev, " ", 1);
	}
	cursor_left(dev, (count - pos) + erase);
}

int serial_poll(device dev, char *buffer, size_t len)
{
	size_t count = 0;	/* characters currently held in the buffer */
	size_t pos = 0;		/* cursor position inside the buffer      */

	if (buffer == 0 || len == 0) {
		return -1;
	}

	for (;;) {
		unsigned char c = serial_read_byte(dev);

		/* Enter: the line is complete. */
		if (c == '\r' || c == '\n') {
			break;
		}

		/* Backspace / Delete key: remove the character before the cursor. */
		if (c == 0x08 || c == 0x7f) {
			if (pos > 0) {
				for (size_t i = pos - 1; i + 1 < count; i++) {
					buffer[i] = buffer[i + 1];
				}
				count--;
				pos--;
				cursor_left(dev, 1);
				redraw(dev, buffer, pos, count, 1);
			}
			continue;
		}

		/* Escape sequence: arrow keys and the forward-delete key. */
		if (c == 0x1b) {
			if (serial_read_byte(dev) != '[') {
				continue;
			}
			unsigned char code = serial_read_byte(dev);

			if (code == 'D') {		/* left arrow */
				if (pos > 0) {
					pos--;
					cursor_left(dev, 1);
				}
			} else if (code == 'C') {	/* right arrow */
				if (pos < count) {
					serial_out(dev, buffer + pos, 1);
					pos++;
				}
			} else if (code == '3') {	/* delete: ESC [ 3 ~ */
				if (serial_read_byte(dev) == '~' && pos < count) {
					for (size_t i = pos; i + 1 < count; i++) {
						buffer[i] = buffer[i + 1];
					}
					count--;
					redraw(dev, buffer, pos, count, 1);
				}
			}
			/* Up / down arrows and anything else are ignored. */
			continue;
		}

		/* Printable ASCII: insert it at the cursor. */
		if (c >= 0x20 && c < 0x7f && count + 1 < len) {
			for (size_t i = count; i > pos; i--) {
				buffer[i] = buffer[i - 1];
			}
			buffer[pos] = (char)c;
			count++;
			pos++;
			serial_out(dev, buffer + pos - 1, count - pos + 1);
			cursor_left(dev, count - pos);
		}
		/* Every other key (tab, control codes, overflow) is discarded. */
	}

	buffer[count] = '\0';
	serial_out(dev, "\r\n", 2);
	return (int)count;
}
