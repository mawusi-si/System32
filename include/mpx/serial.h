#ifndef MPX_SERIAL_H
#define MPX_SERIAL_H

#include <stddef.h>
#include <mpx/device.h>

/**
 @file mpx/serial.h
 @brief Kernel functions and constants for handling serial I/O
*/

/**
 Initializes devices for user input and output
 @param device A serial port to initialize (COM1, COM2, COM3, or COM4)
 @return 0 on success, non-zero on failure
*/
int serial_init(device dev);

/**
 Writes a buffer to a serial port
 @param device The serial port to output to
 @param buffer A pointer to an array of characters to output
 @param len The number of bytes to write
 @return The number of bytes written
*/
int serial_out(device dev, const char *buffer, size_t len);

/**
 Reads a string from a serial port
 @param device The serial port to read data from
 @param buffer A buffer to write data into as it is read from the serial port
 @param count The maximum number of bytes to read
 @return The number of bytes read on success, a negative number on failure
*/   		   

int serial_poll(device dev, char *buffer, size_t len);

/* ===================== R6: interrupt driven serial driver ===================== */

/** Size of the read-ahead ring buffer in each DCB */
#define SERIAL_RING_SIZE 256
struct pcb;

/** What a serial port is doing right now */
enum serial_status {
	SERIAL_IDLE = 0,
	SERIAL_READING = 1,
	SERIAL_WRITING = 2,
};

/**
 Device Control Block, one per serial port. The fields the interrupt handler
 changes are volatile.
 The counts are how many characters have been transferred so far, so when a
 transfer finishes the count is the number to return to the process.
*/
struct dcb {
        size_t cursor;
        int escape_state;
        char echo[1024];
        unsigned int echo_in;
        unsigned int echo_out;
        unsigned int echo_count;

	int open;			/* 1 if the port is open */
	volatile int event;		/* completion flags for READ and WRITE */
	volatile int status;		/* active READ and WRITE flags */

	char *in_buf;			/* requestor's input buffer */
	size_t in_size;			/* max characters to read */
	volatile size_t in_count;	/* characters read so far */

	char *out_buf;			/* requestor's output buffer */
	size_t out_size;		/* characters to write */
	volatile size_t out_count;	/* characters written so far */

	volatile char ring[SERIAL_RING_SIZE];	/* read-ahead ring buffer */
	volatile int ring_in;		/* where the next character goes */
	volatile int ring_out;		/* where the oldest character is */
	volatile int ring_count;	/* characters in the ring right now */

	struct pcb *io_head[2]; /*process whose request is in first in port queue*/
	struct pcb *io_tail[2]; /* processes whose request is last in this port queue*/
};

/** The DCBs, indexed COM1 = 0, COM2 = 1, COM3 = 2, COM4 = 3 */
extern struct dcb serial_dcb[4];
int serial_devno(device dev);

/**
 Opens a serial port for interrupt driven I/O
 @param dev The serial port to open (COM1, COM2, COM3, or COM4)
 @param speed The baud rate (19200 is recommended)
 @return 0 on success, -102 for a bad baud rate, -103 if already open,
 -1 if dev is not a serial port
*/
int serial_open(device dev, int speed);

/**
 Closes a serial port
 @param dev The serial port to close
 @return 0 on success, -201 if the port is not open
*/
int serial_close(device dev);

/**
 Starts a read from a serial port. Characters waiting in the ring buffer are
 used first. If that is not enough the interrupt handler finishes the read.
 @param dev The serial port to read from
 @param buf The buffer to put the characters in
 @param len The maximum number of characters to read
 @return 0 on success, -301 port not open, -302 bad buffer, -303 bad count,
 -304 device busy
*/
int serial_read(device dev, char *buf, size_t len);

/**
 Starts a write to a serial port. The first character is sent here and the
 interrupt handler sends the rest.
 @param dev The serial port to write to
 @param buf The characters to write
 @param len The number of characters to write
 @return 0 on success, -401 port not open, -402 bad buffer, -403 bad count,
 -404 device busy
*/
int serial_write(device dev, char *buf, size_t len);

/* R6 hardware interrupt handling */

void serial_isr(void *);
void serial_interrupt(void);
void serial_input_interrupt(struct dcb *dcb);
void serial_output_interrupt(struct dcb *dcb);

#endif
