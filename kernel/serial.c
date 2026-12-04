#include <mpx/interrupts.h>
#include <mpx/io.h>
#include <mpx/serial.h>
#include <sys_req.h>

enum uart_registers {
	RBR = 0, THR = 0, DLL = 0, IER = 1, DLM = 1, IIR = 2,
	FCR = 2, LCR = 3, MCR = 4, LSR = 5, MSR = 6, SCR = 7,
};

static int initialized[4] = { 0 };

int serial_devno(device dev)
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
        dcb->echo_in = 0;
        dcb->echo_out = 0;
        dcb->echo_count = 0;
	dcb->io_head[0] = dcb->io_head[1] = NULL;
	dcb->io_tail[0] = dcb->io_tail[1] = NULL;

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
        serial_dcb[dno].status = SERIAL_IDLE;
        serial_dcb[dno].event = 0;
        serial_dcb[dno].io_head[0] = NULL;
        serial_dcb[dno].io_head[1] = NULL;
        serial_dcb[dno].io_tail[0] = NULL;
        serial_dcb[dno].io_tail[1] = NULL;
        serial_dcb[dno].in_buf = NULL;
        serial_dcb[dno].out_buf = NULL;

	cli();
	int mask = inb(0x21);
	mask |= (1 << serial_irq(dno));		/* mask this IRQ again */
	outb(0x21, mask);
	sti();

	outb(dev + MCR, 0x00);
	outb(dev + IER, 0x00);
	return 0;
}


static void queue_echo(device dev, struct dcb *dcb, char c)
{
        if (dcb->echo_count < sizeof(dcb->echo)) {
                dcb->echo[dcb->echo_in] = c;
                dcb->echo_in =
                        (dcb->echo_in + 1) % sizeof(dcb->echo);
                dcb->echo_count++;
        }

        outb(dev + IER, inb(dev + IER) | 0x02);
}


static void accept_character(device dev, struct dcb *dcb, char c)
{
        char *buf = dcb->in_buf;
        int deleting = 0;

        /* Handle escape sequences from arrow and Delete keys. */
        if (dcb->escape_state == 1) {
                dcb->escape_state = (c == '[') ? 2 : 0;
                return;
        }

        if (dcb->escape_state == 2) {
                dcb->escape_state = 0;

                if (c == 'D' && dcb->cursor > 0) {
                        dcb->cursor--;
                        queue_echo(dev, dcb, '\b');
                } else if (c == 'C' &&
                           dcb->cursor < dcb->in_count) {
                        queue_echo(dev, dcb, buf[dcb->cursor]);
                        dcb->cursor++;
                } else if (c == '3') {
                        dcb->escape_state = 3;
                }
                return;
        }

        if (dcb->escape_state == 3) {
                dcb->escape_state = 0;

                if (c == '~' && dcb->cursor < dcb->in_count) {
                        deleting = 1;
                } else {
                        return;
                }
        } else if (c == 0x1b) {
                dcb->escape_state = 1;
                return;
        } else if (c == 0x08 || c == 0x7f) {
                if (dcb->cursor == 0) {
                        return;
                }

                dcb->cursor--;
                queue_echo(dev, dcb, '\b');
                deleting = 1;
        }

        /* Remove a character and redraw the remainder. */
        if (deleting) {
                for (size_t i = dcb->cursor;
                     i + 1 < dcb->in_count; i++) {
                        buf[i] = buf[i + 1];
                }

                dcb->in_count--;

                for (size_t i = dcb->cursor;
                     i < dcb->in_count; i++) {
                        queue_echo(dev, dcb, buf[i]);
                }

                queue_echo(dev, dcb, ' ');

                for (size_t i = dcb->cursor;
                     i <= dcb->in_count; i++) {
                        queue_echo(dev, dcb, '\b');
                }

                return;
        }

        /* Complete the read when Enter is pressed. */
        if (c == '\r' || c == '\n') {
                buf[dcb->in_count++] = c;

                queue_echo(dev, dcb, '\r');
                queue_echo(dev, dcb, '\n');

                dcb->status &= ~SERIAL_READING;
                dcb->event |= SERIAL_READING;
                return;
        }

        /* Ignore unsupported control characters. */
        if ((unsigned char)c < 0x20 ||
            (unsigned char)c >= 0x7f) {
                return;
        }

        /* Insert a printable character at the cursor. */
        for (size_t i = dcb->in_count;
             i > dcb->cursor; i--) {
                buf[i] = buf[i - 1];
        }

        buf[dcb->cursor++] = c;
        dcb->in_count++;

        for (size_t i = dcb->cursor - 1;
             i < dcb->in_count; i++) {
                queue_echo(dev, dcb, buf[i]);
        }

        for (size_t i = dcb->cursor;
             i < dcb->in_count; i++) {
                queue_echo(dev, dcb, '\b');
        }

        if (dcb->in_count == dcb->in_size) {
                dcb->status &= ~SERIAL_READING;
                dcb->event |= SERIAL_READING;
        }
}

int serial_read(device dev, char *buf, size_t len)
{
	int dno = serial_devno(dev);
	if (dno == -1) { return -301; }
	if (buf == 0) { return -302; }
	if (len == 0) { return -303; }

	struct dcb *dcb = &serial_dcb[dno];
	if (!dcb->open) { return -301; }
	if (dcb->status & SERIAL_READING) { return -304; }

	/* set up the request, then clear the flag */
	dcb->in_buf = buf;
	dcb->in_size = len;
	dcb->in_count = 0;
        dcb->cursor = 0;
        dcb->escape_state = 0;
	dcb->status |= SERIAL_READING;
	dcb->event &= ~SERIAL_READING;

	/* input interrupts off while we take characters out of the ring */
	unsigned char ier = inb(dev + IER);
	outb(dev + IER, ier & ~0x01);

	while (dcb->ring_count > 0 &&
               (dcb->status & SERIAL_READING)) {
                char c = dcb->ring[dcb->ring_out];

                dcb->ring_out =
                        (dcb->ring_out + 1) % SERIAL_RING_SIZE;

                dcb->ring_count--;
                accept_character(dev, dcb, c);
        }

        outb(dev + IER, inb(dev + IER) | (ier & 0x01));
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
	if (dcb->status & SERIAL_WRITING) { return -404; }

	dcb->out_buf = buf;
	dcb->out_size = len;
	dcb->out_count = 0;
	dcb->status |= SERIAL_WRITING;
	dcb->event &= ~SERIAL_WRITING;

	
	outb(dev + IER, inb(dev + IER) | 0x02);	/* turn on write interrupts */
	return 0;
}

/* Return the serial device associated with a DCB */
static device dcb_device(struct dcb *dcb)
{
	if (dcb == &serial_dcb[0]){
		return COM1;
	}
	if (dcb == &serial_dcb[1]){
		return COM2;
	}

	if (dcb == &serial_dcb[2]){
		return COM3;
	}

	if (dcb == &serial_dcb[3]){
		return COM4;
	}

	return (device)0;
}

/* Handle an incoming serial character */

void serial_input_interrupt(struct dcb *dcb)
{
        if (dcb == NULL || !dcb->open) {
                return;
        }

        device dev = dcb_device(dcb);

        if (dev == (device)0) {
                return;
        }

        char c = (char)inb(dev + RBR);

        if ((dcb->status & SERIAL_READING) &&
            dcb->in_buf != NULL &&
            dcb->in_count < dcb->in_size) {

                accept_character(dev, dcb, c);

        } else if (dcb->ring_count < SERIAL_RING_SIZE) {
                dcb->ring[dcb->ring_in] = c;

                dcb->ring_in =
                        (dcb->ring_in + 1) % SERIAL_RING_SIZE;

                dcb->ring_count++;
        }
}

/* Handle a serial transmit interrupt. */

void serial_output_interrupt(struct dcb *dcb)
{
        if (dcb == NULL || !dcb->open) {
                return;
        }

        device dev = dcb_device(dcb);
        if (dev == (device)0) {
                return;
        }

        if ((dcb->status & SERIAL_WRITING) &&
            dcb->out_count > 0) {

                if (dcb->out_count < dcb->out_size) {
                        outb(dev + THR,
                             dcb->out_buf[dcb->out_count++]);
                        return;
                }

                dcb->status &= ~SERIAL_WRITING;
                dcb->event |= SERIAL_WRITING;
        }

        if (dcb->echo_count > 0) {
                outb(dev + THR, dcb->echo[dcb->echo_out]);
                dcb->echo_out =
                        (dcb->echo_out + 1) % sizeof(dcb->echo);
                dcb->echo_count--;
                return;
        }

        if (dcb->status & SERIAL_WRITING) {
                outb(dev + THR,
                     dcb->out_buf[dcb->out_count++]);
                return;
        }

        outb(dev + IER, inb(dev + IER) & ~0x02);
}

void serial_interrupt(void)
{
	cli();

	/* Check each serial device*/

	for (int i = 0; i < 4; i++) {
		struct dcb *dcb = &serial_dcb[i];

		if (!dcb->open) {
			continue;
		}

		device dev = dcb_device(dcb);

		/* Process pending interrupts for this device */
		while(1){
			unsigned char iir = inb(dev + IIR);

			/* Bit 0 set means no interrupt is pending */
			if (iir & 0x01){
				break;
			}

			/* Determine interrupt type */
			switch (iir & 0x0E){

				case 0x04:
					/* Received data available */
					serial_input_interrupt(dcb);
					break;
				case 0x0C:
					/* Character receive timeout */
					serial_input_interrupt(dcb);
					break;
				case 0x02:
					/* Transmitter holding register empty */
					serial_output_interrupt(dcb);
					break;
				case 0x06:
					/* receiver line status */
					(void)inb(dev + LSR);
					break;
				case 0x00:
					/* Modem status */
					(void)inb(dev + MSR);
					break;
				default:
					break;
			}

			/* Avoid looping on an unknown interrupt type */
			unsigned char type = iir & 0x0E;

			if (type != 0x04 &&
				type != 0x0C &&
				type != 0x02 &&
				type != 0x06 &&
				type != 0x00){
				break;
				}
		}
	}

	/* send end of interrupt to the PIC */
	outb(0x20, 0x20);

	/* Interrupt state is restored by iret */
}
