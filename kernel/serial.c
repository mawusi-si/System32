#include <mpx/interrupts.h>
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

/* ===================== R6: interrupt driven serial driver ===================== */

struct dcb serial_dcb[4];

/* Jake's assembly ISR. Weak so the kernel still links until it exists. */
extern void serial_isr(void *) __attribute__((weak));

/* COM1 and COM3 are IRQ 4, COM2 and COM4 are IRQ 3. */
static int serial_irq(int dno)
{
	return (dno % 2 == 0) ? 4 : 3;
}

int serial_open(device dev, int speed)
{
	int dno = serial_devno(dev);
	if (dno == -1) { return -1; }

	/* no event flag pointer anymore, the flag lives in the DCB */
	if (speed <= 0 || 115200 / speed == 0) { return -102; }
	int divisor = 115200 / speed;

	struct dcb *dcb = &serial_dcb[dno];
	if (dcb->open) { return -103; }

	dcb->open = 1;
	dcb->event = 0;
	dcb->status = SERIAL_IDLE;
	dcb->in_buf = 0;
	dcb->in_size = 0;
	dcb->in_count = 0;
	dcb->out_buf = 0;
	dcb->out_size = 0;
	dcb->out_count = 0;
	dcb->ring_in = 0;
	dcb->ring_out = 0;
	dcb->ring_count = 0;

	int irq = serial_irq(dno);
	idt_install(0x20 + irq, serial_isr);

	outb(dev + LCR, 0x80);			/* DLAB on so we can set the speed */
	outb(dev + DLL, divisor & 0xff);
	outb(dev + DLM, (divisor >> 8) & 0xff);
	outb(dev + LCR, 0x03);			/* 8 data bits, 1 stop bit, no parity */

	cli();
	int mask = inb(0x21);
	mask &= ~(1 << irq);			/* unmask this IRQ */
	outb(0x21, mask);
	sti();

	outb(dev + MCR, 0x08);			/* turn on serial interrupts */
	outb(dev + IER, 0x01);			/* input ready interrupts only */
	return 0;
}

int serial_close(device dev)
{
	int dno = serial_devno(dev);
	if (dno == -1 || !serial_dcb[dno].open) { return -201; }

	serial_dcb[dno].open = 0;

	cli();
	int mask = inb(0x21);
	mask |= (1 << serial_irq(dno));		/* mask this IRQ again */
	outb(0x21, mask);
	sti();

	outb(dev + MCR, 0x00);
	outb(dev + IER, 0x00);
	return 0;
}

int serial_read(device dev, char *buf, size_t len)
{
	int dno = serial_devno(dev);
	if (dno == -1) { return -301; }
	if (buf == 0) { return -302; }
	if (len == 0) { return -303; }

	struct dcb *dcb = &serial_dcb[dno];
	if (!dcb->open) { return -301; }
	if (dcb->status != SERIAL_IDLE) { return -304; }

	/* set up the request, then clear the flag */
	dcb->in_buf = buf;
	dcb->in_size = len;
	dcb->in_count = 0;
	dcb->status = SERIAL_READING;
	dcb->event = 0;

	/* input interrupts off while we take characters out of the ring */
	unsigned char ier = inb(dev + IER);
	outb(dev + IER, ier & ~0x01);

	int done = 0;
	while (dcb->ring_count > 0 && !done) {
		char c = dcb->ring[dcb->ring_out];
		dcb->ring_out = (dcb->ring_out + 1) % SERIAL_RING_SIZE;
		dcb->ring_count--;
		buf[dcb->in_count] = c;
		dcb->in_count++;
		if (dcb->in_count == len || c == '\r' || c == '\n') {
			done = 1;
		}
	}

	/* if it's not done, the interrupt handler will finish it */
	if (done) {
		dcb->status = SERIAL_IDLE;
		dcb->event = 1;
	}

	outb(dev + IER, ier);
	return 0;
}

int serial_write(device dev, char *buf, size_t len)
{
	int dno = serial_devno(dev);
	if (dno == -1) { return -401; }
	if (buf == 0) { return -402; }
	if (len == 0) { return -403; }

	struct dcb *dcb = &serial_dcb[dno];
	if (!dcb->open) { return -401; }
	if (dcb->status != SERIAL_IDLE) { return -404; }

	dcb->out_buf = buf;
	dcb->out_size = len;
	dcb->out_count = 1;		/* the first character goes out below */
	dcb->status = SERIAL_WRITING;
	dcb->event = 0;

	outb(dev + THR, buf[0]);
	outb(dev + IER, inb(dev + IER) | 0x02);	/* turn on write interrupts */
	return 0;
}
