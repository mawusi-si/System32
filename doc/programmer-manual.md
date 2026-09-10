1. Module Overview
    File: kernel/serial.c
    Purpose: UART initialization, raw output, and the line-editing input reader

    File: kernel/rtc.c
    Purpose: Read/Write access to the CMOS real-time clock (date and time)

    File: uer/command_handler.c
    Purpose: The top-level command loop and every built-in command

2. Public API - kernel/serial.c
    int serial_init(device dev);
        Parameters: dev - one of COM1 - COM4 from <mpx/device.h>
        Returns: 0 on success; -1 if dev is not a recognized device
        Description: Configures the UART for dev and marks the device as initialized. Must be called once per device before serial_out or serial_poll is used on it
    
    int serial_out(device dev, const char *buffer, size_t len)
        Parameters: dev -an initialized device
                    buffer - bytes to transmit
                    len - number of bytes in buffer to send
        returns: Number of bytes written, cast to int; -1 if dev is invalid or was never initialized
        Description: Writes len bytes to the UART one at a time via outb. Does not block on the transmit-ready bit - intended for the emulator/hardware this course targets, where the FIFO keeps up with byte-at-a-time writes

    int serial_poll(device dev, char *buffer, size_t len)
        Parameters: 
                    dev - an initialized    device to read from
                    buffer - caller supplied storage for the resulting line, including its terminator
                    len - total size of buffer in bytes
        Returns: Number of characters in the completed line (not counting the terminator), or -1 if buffer is null or len is 0
        Description: Blocks, reading one byte at a time from dev, until the user presses Enter or the buffer fills. Supports in-place line editing: backspace/delete erase the character to the left of the cursor; the escape sequences ESC [D , ESC [C andESC [3. Moce the cursor left, move it right, and forward-delete, respectively.
Internal helpers:
    serial_devno(dev): Maps a device constant to a small index used for the initialized [] table; returns -1 for an unknown device

    serial_read_byte(dev): spins on the line status register until a byte is available, then returns it

    cursor_left(dev, n): send n backspace characters to moce the terminals visible cursor left

    redraw(dev, buffer, pos, count, erase): Rewrites the on-screen tail of the line after and insert/delete and returns the cursor to pos; erase blanks are written to clear characters left over from the edit

3. Public API - kernel/rtc.c
    Void rtc_get_time (int *hours, int *minutes, int *seconds)
        Parameters: Non-null pointers that receive the current hour (0-23), minute (0-59), and second (0-59)
        Returns: nothing. values are written through supplies pointers
        Description: Reads the CMOS RTC hour/minute/second registers, converts each from BCD to decimal, and stores the results
    
    void rtc_get_date(int *month, int *day, int *year);
        Parameters: Non-null pointers receive the current month (1-12), day (1-31), and two-digit year
        Returns: Nothing. Values are written through the supplied pointers
        Description: Reads the CMOS RTC month/day/year registers and converts each from BCD ro decimal

    void rtc_set_time(int hours, int minutes, int seconds);
        Paramters: hours 0-23, minutes 0-59, seconds 0-59. Caller is responsible for range-checking; out-of-range values are written as is
        Returns: nothing
        Description: Disables interrupts, sets status Register B's SET bit to halt clock updates, writes all three fields, clears the SET bit, and re-enavles interrupts
    
    void rtc_set_date(int month, int day, int year);
        Parameters: month 1-12, day valid for month/year, year 0-99. caller is responsible for range-checking
        returns: nothing
        Description: Same halt/write/resume sequence as rtc_set_time, applied to the month, day, and year registers

Internal Helpers:
    rtc_read(reg)/rtc_write(reg, value): Select an RTC register via the index port and read/write its value through the data port
    bcd_to_decimal(bcd): Convert an 8-bit BCD byte to a normal integer and back
    is_leap_year(full_year): Standard Gregorian leap-year rule, given a 4-digit year
    rtc_wait_for_stable(): Polls status register A's UIP bit so a read/write doesn't race an in-progress clock tick

4. Public API - user/command_handler.c
    void command_handler(void)
        parameters: none
        Returns: Nothing. Returns to its caller only after a confirmed shutdown
        Description: The command loop: prints a welcome banner, then repeatedly prompts with MPX>, reads one line via sys_req(READ, COM1, ...), matches it against the built in commands and dispatches to the matching cmd function.

Command implementations and helpers (static):
    cmd_version(void): Prints the version string and the compiler-supplied build date/time

    cmd_get_time(void): calls rtc_get_time and prints the result as hh:mm:ss

    cmd_get_date(void): Calls rtc_get_date and prints the result as mm/dd/yyyy

    cmd_set_time(const char *args): Parses three numbers from args, range-checks hours/minutes/seconds, calls rtc_set_time on success, and prints a usage or range error otherwise

    cmd_set_date(const char *args):  Parses three numbers from args, range-checks month/day/year, calls rtc_set_date on success, and prints a usage or range error otherwise

    cmd_help(const char *args): with an empty args, prints the full command list; with a recognized command name, prints that commands detailed usage; otherwise prints "no help available"

    cmd_shutdown(void): prompts for confirmation via sys_req(Read, ...). returns 1 for yes, 0 otherwise

    print(const char *s): Wraps sys_req(Write, COM1, s, strlen(s)) for null-terminared strings

    put_two_digits(buf, value): writes value % 100 into buf[0..1] as two zero-padded ASCII digits

    match(line, prefix): Returns a pointer to the text after prefix if line begins with that whole word; otherwise returns NULL

    parse_numbers(s, out, n): Extracts exactly n non-negative integers from s, treating any run of non-digit characters as a seperator. Returns 1 on success, 0 if the count of numbers found does not equal n

    days_in_month(month, year): Returns the number of days in month for the given two-digit year, accounting for leap years

5. Data Types

    enum uart_registers  -  kernal/serial.c

        purpose: Byte offsets from a UART's base I/O port for each internal register. Several names share the same offset because the UART reuses one port for different purposes depending on mode

    
