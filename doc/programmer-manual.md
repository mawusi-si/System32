# MPX R1 Programmer's Manual

## 1. Introduction

This manual documents the functions, internal helpers, and data types implemented for MPX Module R1.

R1 provides three main components:

* Serial communication in `kernel/serial.c`
* Real-time clock access in `kernel/rtc.c`
* The command interface in `user/command_handler.c`

---

## 2. Serial I/O — `kernel/serial.c`

The serial module provides UART initialization, output, and line-editing input.

### 2.1 `serial_init()`

```c
int serial_init(device dev);
```

**Purpose:** Initializes a UART device and marks it as initialized.

**Parameters:**

* `dev` — Serial device (`COM1`–`COM4`).

**Return:**

* `0` — Success.
* `-1` — Invalid device.

The device must be initialized before `serial_out()` or `serial_poll()` is used on it.

### 2.2 `serial_out()`

```c
int serial_out(device dev, const char *buffer, size_t len);
```

**Purpose:** Writes bytes to a serial device.

**Parameters:**

* `dev` — Initialized serial device.
* `buffer` — Data to transmit.
* `len` — Number of bytes to transmit.

**Return:**

* Number of bytes written.
* `-1` — Invalid or uninitialized device.

The function writes each byte using `outb()`.

### 2.3 `serial_poll()`

```c
int serial_poll(device dev, char *buffer, size_t len);
```

**Purpose:** Reads a command line from a serial device.

**Parameters:**

* `dev` — Serial device to read from.
* `buffer` — Caller-provided input buffer.
* `len` — Total size of the buffer.

**Return:**

* Number of characters read, excluding the terminator.
* `-1` — `buffer` is `NULL` or `len` is zero.

The function blocks until Enter is pressed or the buffer fills. It supports printable characters, backspace, delete, and cursor movement.

Supported escape sequences include:

* `ESC [ D` — Move cursor left.
* `ESC [ C` — Move cursor right.
* `ESC [ 3 ~` — Forward delete.

Up and down arrows are ignored.

The function stores at most `len - 1` characters and adds a null terminator.

### 2.4 Serial Internal Helpers

#### `serial_devno()`

```c
static int serial_devno(device dev);
```

Maps `COM1`–`COM4` to internal indexes `0`–`3`.

**Return:**

* `0`–`3` — Valid device.
* `-1` — Unknown device.

#### `serial_read_byte()`

```c
static unsigned char serial_read_byte(device dev);
```

Waits for a byte to become available in the UART and returns it.

#### `cursor_left()`

```c
static void cursor_left(device dev, size_t n);
```

Sends `n` backspace characters to move the terminal cursor left.

#### `redraw()`

```c
static void redraw(device dev, const char *buffer, size_t pos,
                   size_t count, size_t erase);
```

Redraws the portion of the command line affected by an insertion or deletion and returns the cursor to the correct position.

---

## 3. Real-Time Clock — `kernel/rtc.c`

The RTC module provides access to the CMOS real-time clock for date and time.

### 3.1 `rtc_get_time()`

```c
void rtc_get_time(int *hours, int *minutes, int *seconds);
```

**Purpose:** Reads the current time from the CMOS RTC.

**Parameters:**

* `hours` — Receives the hour (`0`–`23`).
* `minutes` — Receives the minutes (`0`–`59`).
* `seconds` — Receives the seconds (`0`–`59`).

**Return:** None.

The RTC values are converted from BCD to decimal before being stored.

### 3.2 `rtc_set_time()`

```c
void rtc_set_time(int hours, int minutes, int seconds);
```

**Purpose:** Sets the CMOS RTC time.

**Parameters:**

* `hours` — Hour (`0`–`23`).
* `minutes` — Minutes (`0`–`59`).
* `seconds` — Seconds (`0`–`59`).

**Return:** None.

The caller is responsible for range checking. The function disables interrupts, pauses RTC updates, writes the values, and then resumes RTC updates.

### 3.3 `rtc_get_date()`

```c
void rtc_get_date(int *month, int *day, int *year);
```

**Purpose:** Reads the current date from the CMOS RTC.

**Parameters:**

* `month` — Receives the month (`1`–`12`).
* `day` — Receives the day.
* `year` — Receives the two-digit year.

**Return:** None.

RTC values are converted from BCD to decimal.

### 3.4 `rtc_set_date()`

```c
void rtc_set_date(int month, int day, int year);
```

**Purpose:** Sets the CMOS RTC date.

**Parameters:**

* `month` — Month (`1`–`12`).
* `day` — Valid day for the specified month and year.
* `year` — Two-digit year (`0`–`99`).

**Return:** None.

The caller is responsible for range checking. The function pauses RTC updates while writing the date.

### 3.5 RTC Internal Helpers

#### `rtc_read()`

```c
static unsigned char rtc_read(unsigned char reg);
```

Selects an RTC register through the index port and reads its value from the data port.

#### `rtc_write()`

```c
static void rtc_write(unsigned char reg, unsigned char value);
```

Selects an RTC register and writes a value to it.

#### `bcd_to_decimal()`

```c
static int bcd_to_decimal(unsigned char bcd);
```

Converts an 8-bit BCD value into a normal integer.

#### `decimal_to_bcd()`

```c
static unsigned char decimal_to_bcd(int value);
```

Converts a decimal integer into the BCD format used by the RTC.

#### `rtc_wait_for_stable()`

```c
static void rtc_wait_for_stable(void);
```

Waits for the RTC update-in-progress flag to clear before accessing clock values.

---

## 4. Command Handler — `user/command_handler.c`

The command handler provides the main MPX user interface and dispatches the built-in commands.

### 4.1 `command_handler()`

```c
void command_handler(void);
```

**Purpose:** Runs the main MPX command loop.

**Parameters:** None.

**Return:** None during normal operation. The function returns to its caller only after the user confirms shutdown.

The function displays the welcome message, prompts with `MPX>`, reads input through `sys_req()`, identifies the command, and calls the appropriate command function.

### 4.2 Command Functions

#### `cmd_version()`

```c
static void cmd_version(void);
```

Displays the MPX version and compiler-supplied build date and time.

#### `cmd_get_time()`

```c
static void cmd_get_time(void);
```

Calls `rtc_get_time()` and displays the current time as `hh:mm:ss`.

#### `cmd_get_date()`

```c
static void cmd_get_date(void);
```

Calls `rtc_get_date()` and displays the current date as `mm/dd/yyyy`.

#### `cmd_set_time()`

```c
static void cmd_set_time(const char *args);
```

Parses three numbers, validates the hour, minute, and second ranges, and calls `rtc_set_time()`.

#### `cmd_set_date()`

```c
static void cmd_set_date(const char *args);
```

Parses three numbers, validates the date, and calls `rtc_set_date()`.

#### `cmd_help()`

```c
static void cmd_help(const char *args);
```

Displays the complete command list or detailed help for a recognized command.

#### `cmd_shutdown()`

```c
static int cmd_shutdown(void);
```

Asks the user to confirm system shutdown.

**Return:**

* `1` — Shutdown confirmed.
* `0` — Shutdown cancelled.

### 4.3 Command Handler Internal Helpers

#### `print()`

```c
static void print(const char *s);
```

Writes a null-terminated string to COM1 using `sys_req()`.

#### `put_two_digits()`

```c
static void put_two_digits(char *buf, int value);
```

Converts a value into two zero-padded ASCII digits.

#### `match()`

```c
static const char *match(const char *line, const char *prefix);
```

Checks whether a command line begins with a specified whole command word and returns a pointer to the remaining arguments.

#### `parse_numbers()`

```c
static int parse_numbers(const char *s, int *out, int n);
```

Extracts exactly `n` non-negative integers from a string.

**Return:**

* `1` — Correct number of values found.
* `0` — Incorrect number of values.

Non-digit characters are treated as separators.

#### `is_leap_year()`

```c
static int is_leap_year(int full_year);
```

Determines whether a year is a leap year using the standard Gregorian rule.

#### `days_in_month()`

```c
static int days_in_month(int month, int year);
```

Returns the number of days in a specified month, including leap-year handling for February.

---

## 5. Data Types and Constants

### 5.1 `device`

Defined in `include/mpx/device.h`.

`device` is an enumeration representing the base I/O address of an MPX serial port.

The available devices are:

- `COM1` — `0x3F8`
- `COM2` — `0x2F8`
- `COM3` — `0x3E8`
- `COM4` — `0x2E8`

The type is used by the serial functions to identify which UART device should be initialized, read from, or written to.

### 5.2 `enum uart_registers`

Defined in `kernel/serial.c`.

This enumeration provides byte offsets for UART registers.

Important registers include:

* `RBR` — Receive Buffer Register.
* `THR` — Transmitter Holding Register.
* `IER` — Interrupt Enable Register.
* `IIR` — Interrupt Identification Register.
* `FCR` — FIFO Control Register.
* `LCR` — Line Control Register.
* `MCR` — Modem Control Register.
* `LSR` — Line Status Register.
* `MSR` — Modem Status Register.
* `SCR` — Scratch Register.

Some registers share the same offset because the UART uses the same port for different purposes.

### 5.3 RTC Constants

The RTC uses:

* `RTC_INDEX` — `0x70`, the RTC index port.
* `RTC_DATA` — `0x71`, the RTC data port.

Additional constants identify RTC registers and status bits used when reading and writing the clock.

---

## 6. External MPX Interfaces

R1 uses existing MPX interfaces but does not create them.

### `sys_req()`

Used by the command handler to read user input and write output through COM1.

### `inb()`

Reads a byte from an I/O port.

### `outb()`

Writes a byte to an I/O port.

---

## 7. Error Handling

Serial functions return `-1` for invalid devices or invalid input buffers where specified.

The command handler validates command arguments and displays usage or range errors when invalid time or date values are entered.

The command handler also displays an error message when an unrecognized command is entered.
