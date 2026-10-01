# MPX Programmer's Manual

## 1. Introduction

This manual documents the current implementation of the MPX operating system project through Module R2.

The system currently includes:

- Serial communication and terminal input
- Real-time clock access
- An interactive command handler
- Process Control Blocks (PCBs)
- Process queues
- Process creation and management commands

The main files covered by this manual are:

- `kernel/serial.c` — Serial communication
- `kernel/rtc.c` — Real-time clock
- `kernel/pcb.c` — PCB and queue management
- `user/command_handler.c` — MPX command interface
- `include/mpx/pcb.h` — PCB structure and constants

---

# 2. Serial I/O — `kernel/serial.c`

The serial module provides UART initialization, output, and line-editing input. MPX uses the serial interface as its main terminal interface.

## 2.1 `serial_init()`

```c
int serial_init(device dev);
```

Purpose:

Initializes a UART device and marks it as initialized.

Parameters:

- `dev` — Serial device (`COM1`–`COM4`).

Return:

- `0` — Success.
- `-1` — Invalid device.

The device must be initialized before `serial_out()` or `serial_poll()` is used.

## 2.2 `serial_out()`

```c
int serial_out(device dev, const char *buffer, size_t len);
```

Purpose:

Writes bytes to an initialized serial device.

Parameters:

- `dev` — Serial device.
- `buffer` — Data to transmit.
- `len` — Number of bytes to transmit.

Return:

- Number of bytes written.
- `-1` — Invalid or uninitialized device.

The function transmits each byte through the UART using `outb()`.

## 2.3 `serial_poll()`

```c
int serial_poll(device dev, char *buffer, size_t len);
```

Purpose:

Reads a command line from a serial device.

Parameters:

- `dev` — Serial device.
- `buffer` — Input buffer.
- `len` — Total size of the buffer.

Return:

- Number of characters read, excluding the null terminator.
- `-1` — Invalid buffer or buffer size.

The function waits until Enter is pressed or the buffer becomes full.

It supports:

- Printable characters
- Backspace
- Delete
- Left arrow
- Right arrow

Supported escape sequences include:

- `ESC [ D` — Move cursor left.
- `ESC [ C` — Move cursor right.
- `ESC [ 3 ~` — Forward delete.

Up and down arrows are ignored.

The function stores at most `len - 1` characters and adds a null terminator.

## 2.4 Serial Internal Helpers

### `serial_devno()`

```c
static int serial_devno(device dev);
```

Maps `COM1`–`COM4` to internal indexes `0`–`3`.

Returns `-1` for an invalid device.

### `serial_read_byte()`

```c
static unsigned char serial_read_byte(device dev);
```

Waits until a byte becomes available from the UART and returns it.

### `cursor_left()`

```c
static void cursor_left(device dev, size_t n);
```

Moves the terminal cursor left by sending backspace characters.

### `redraw()`

```c
static void redraw(device dev, const char *buffer,
                   size_t pos, size_t count, size_t erase);
```

Redraws the affected portion of the command line after insertion or deletion and restores the cursor to the correct position.

---

# 3. Real-Time Clock — `kernel/rtc.c`

The RTC module provides access to the CMOS real-time clock.

## 3.1 `rtc_get_time()`

```c
void rtc_get_time(int *hours, int *minutes, int *seconds);
```

Purpose:

Reads the current time from the RTC.

Parameters:

- `hours` — Receives hours (`0`–`23`).
- `minutes` — Receives minutes (`0`–`59`).
- `seconds` — Receives seconds (`0`–`59`).

RTC values are converted from BCD to decimal.

## 3.2 `rtc_set_time()`

```c
void rtc_set_time(int hours, int minutes, int seconds);
```

Purpose:

Writes a new time to the RTC.

The caller performs range validation before calling this function.

The function disables interrupts, pauses RTC updates, writes the new values, and then resumes RTC operation.

## 3.3 `rtc_get_date()`

```c
void rtc_get_date(int *month, int *day, int *year);
```

Purpose:

Reads the current date from the RTC.

Parameters:

- `month` — Month (`1`–`12`).
- `day` — Day.
- `year` — Two-digit year.

The RTC values are converted from BCD to decimal.

## 3.4 `rtc_set_date()`

```c
void rtc_set_date(int month, int day, int year);
```

Purpose:

Writes a new date to the RTC.

The caller validates the date before calling the function.

## 3.5 RTC Internal Helpers

### `rtc_read()`

```c
static unsigned char rtc_read(unsigned char reg);
```

Reads a value from an RTC register.

### `rtc_write()`

```c
static void rtc_write(unsigned char reg, unsigned char value);
```

Writes a value to an RTC register.

### `bcd_to_decimal()`

```c
static int bcd_to_decimal(unsigned char bcd);
```

Converts an RTC BCD value to a normal integer.

### `decimal_to_bcd()`

```c
static unsigned char decimal_to_bcd(int value);
```

Converts a decimal integer to BCD.

### `rtc_wait_for_stable()`

```c
static void rtc_wait_for_stable(void);
```

Waits until the RTC update-in-progress flag clears.

---

# 4. Process Control Block — `include/mpx/pcb.h`

Each MPX process is represented by a Process Control Block.

## 4.1 `struct pcb`

```c
struct pcb {
    char name[PCB_NAME_LENGTH];

    int class;
    int priority;

    int state;
    int suspended;

    unsigned char *stack;
    unsigned char *stack_pointer;

    struct pcb *prev;
    struct pcb *next;

    int queued;
};
```

Fields:

- `name` — Process name. The name can contain up to 8 characters.
- `class` — `USER_PROCESS` or `SYSTEM_PROCESS`.
- `priority` — Process priority from `0` to `9`, where `0` is the highest priority.
- `state` — `READY`, `RUNNING`, or `BLOCKED`.
- `suspended` — `NOT_SUSPENDED` or `SUSPENDED`.
- `stack` — Base address of the process stack.
- `stack_pointer` — Current stack pointer.
- `prev` — Previous PCB in a queue.
- `next` — Next PCB in a queue.
- `queued` — Indicates whether the PCB is currently in a queue.

## 4.2 Process Classes

```text
USER_PROCESS   = 0
SYSTEM_PROCESS = 1
```

System processes are protected from several user commands.

The command handler prevents system processes from being:

- Deleted
- Blocked
- Suspended
- Assigned a new priority

## 4.3 Process States

```text
READY   = 0
RUNNING = 1
BLOCKED = 2
```

`READY` means the process can execute.

`RUNNING` represents a currently executing process and is provided for later modules.

`BLOCKED` means the process is waiting and cannot currently execute.

## 4.4 Suspension States

```text
NOT_SUSPENDED = 0
SUSPENDED     = 1
```

Suspension is maintained separately from the execution state.

For example, a process can be:

- Ready and not suspended
- Ready and suspended
- Blocked and not suspended
- Blocked and suspended

## 4.5 PCB Constants

```text
PCB_NAME_LENGTH = 9
PCB_STACK_SIZE  = 1024
```

`PCB_NAME_LENGTH` includes the null terminator, allowing an 8-character process name.

Each PCB receives a 1024-byte stack.

---

# 5. PCB Subsystem — `kernel/pcb.c`

The PCB subsystem handles PCB allocation, initialization, searching, queue management, and freeing.

## 5.1 Process Queues

MPX currently maintains four doubly linked queues:

```c
static struct pcb *ready_head;
static struct pcb *ready_tail;

static struct pcb *blocked_head;
static struct pcb *blocked_tail;

static struct pcb *suspended_ready_head;
static struct pcb *suspended_ready_tail;

static struct pcb *suspended_blocked_head;
static struct pcb *suspended_blocked_tail;
```

A PCB's `state` and `suspended` fields determine which queue contains it.

| State | Suspended | Queue |
|---|---|---|
| `READY` | `NOT_SUSPENDED` | Ready |
| `BLOCKED` | `NOT_SUSPENDED` | Blocked |
| `READY` | `SUSPENDED` | Suspended Ready |
| `BLOCKED` | `SUSPENDED` | Suspended Blocked |

Ready queues are priority ordered.

Lower numerical priorities appear first:

```text
Priority 0
Priority 1
Priority 2
...
Priority 9
```

PCBs with equal priorities remain in FIFO order.

Blocked queues use FIFO ordering.

Whenever `state`, `suspended`, or `priority` changes, the PCB must first be removed from its current queue and then reinserted into the correct position.

## 5.2 `pcb_allocate()`

```c
struct pcb *pcb_allocate(void);
```

Purpose:

Allocates memory for a PCB and its stack.

The function:

1. Allocates the PCB with `sys_alloc_mem()`.
2. Initializes the PCB memory.
3. Allocates a `PCB_STACK_SIZE` stack.
4. Initializes the stack.
5. Sets the initial stack pointer.
6. Initializes the PCB's default values.

Default values include:

```text
class     = USER_PROCESS
priority  = 0
state     = READY
suspended = NOT_SUSPENDED
queued    = 0
```

Return:

- Pointer to the new PCB.
- `NULL` if allocation fails.

The PCB is not automatically inserted into a queue.

## 5.3 `pcb_free()`

```c
int pcb_free(struct pcb *p);
```

Purpose:

Attempts to free a PCB and its stack.

The PCB cannot still be in a queue when this function is called.

`pcb_free()` uses `sys_free_mem()` for the stack and PCB memory.

At the current stage of MPX, a complete heap-management free implementation is not available. `sys_free_mem()` will not perform actual memory reclamation until the later heap-management module installs a free function using `sys_set_heap_functions()`.

Because of this, PCB deletion currently removes the PCB from MPX's queues, but its allocated memory cannot yet be reclaimed.

## 5.4 `pcb_setup()`

```c
struct pcb *pcb_setup(const char *name, int class, int priority);
```

Purpose:

Creates and initializes a PCB.

Validation includes:

- Name cannot be empty.
- Name must fit inside `PCB_NAME_LENGTH`.
- Class must be valid.
- Priority must be between `0` and `9`.
- Process name must not already exist.

The function calls `pcb_allocate()`, copies the process name, and initializes the requested class and priority.

The returned PCB is not automatically inserted into a queue.

## 5.5 `pcb_find()`

```c
struct pcb *pcb_find(const char *name);
```

Purpose:

Searches all process queues for a PCB with the requested name.

The queues are searched in this order:

1. Ready
2. Blocked
3. Suspended Ready
4. Suspended Blocked

Return:

- Pointer to the matching PCB.
- `NULL` if the PCB cannot be found.

Process names are compared exactly and are case-sensitive.

## 5.6 `pcb_insert()`

```c
void pcb_insert(struct pcb *pcb);
```

Purpose:

Inserts a PCB into the correct queue.

The PCB's `state` and `suspended` values determine the queue.

Ready PCBs are inserted according to priority.

Blocked PCBs are inserted using FIFO ordering.

The function prevents a PCB from being inserted again when `queued` is already set.

After successful insertion:

```text
queued = 1
```

## 5.7 `pcb_remove()`

```c
int pcb_remove(struct pcb *pcb);
```

Purpose:

Removes a PCB from its current queue.

Return:

- `0` — Success.
- `-1` — Failure.

The function updates the neighboring `prev` and `next` pointers as well as the queue's head and tail when necessary.

After removal:

```text
prev   = NULL
next   = NULL
queued = 0
```

Removing a PCB does not free its memory.

## 5.8 Queue Access Functions

```c
struct pcb *pcb_ready_head(void);
struct pcb *pcb_blocked_head(void);
struct pcb *pcb_suspended_ready_head(void);
struct pcb *pcb_suspended_blocked_head(void);
```

These functions return the first PCB in their respective queues.

The command handler uses these functions to display process information without directly modifying the queue structures.

## 5.9 PCB Internal Helpers

### `copy_name()`

```c
static void copy_name(char *destination, const char *source);
```

Copies a process name while ensuring null termination.

### `get_head()`

```c
static struct pcb **get_head(struct pcb *p);
```

Returns the appropriate queue head based on the PCB's state and suspension status.

### `get_tail()`

```c
static struct pcb **get_tail(struct pcb *p);
```

Returns the appropriate queue tail.

### `insert_ready_queue()`

Inserts a PCB into a ready queue according to priority.

PCBs with equal priority maintain FIFO ordering.

### `insert_blocked_queue()`

Inserts a PCB at the tail of a blocked queue.

---

# 6. Command Handler — `user/command_handler.c`

The command handler provides the main user interface for MPX.

## 6.1 `command_handler()`

```c
void command_handler(void);
```

The function:

1. Displays the MPX welcome message.
2. Displays the `MPX>` prompt.
3. Reads input from COM1 using `sys_req()`.
4. Determines which command was entered.
5. Calls the appropriate command function.
6. Repeats until shutdown is confirmed.

The currently supported commands are:

```text
help
version

create
delete
block
unblock
suspend
resume
set priority
show pcb
show ready
show blocked
show all

get time
set time
get date
set date

shutdown
```

---

# 7. Process Management Commands

## 7.1 `cmd_create()`

```c
static void cmd_create(const char *args);
```

Command:

```text
create <name> <class> <priority>
```

Creates a new PCB.

Class values:

```text
0 = User
1 = System
```

Priority must be between `0` and `9`.

The command validates the arguments, prevents duplicate names, calls `pcb_setup()`, and inserts the new PCB into the appropriate queue.

## 7.2 `cmd_delete()`

```c
static void cmd_delete(const char *args);
```

Command:

```text
delete <name>
```

Deletes a user process from MPX.

The command:

1. Finds the PCB.
2. Rejects system processes.
3. Removes the PCB from its queue.
4. Attempts to free its memory.

Memory reclamation is dependent on the heap-management functionality implemented in a later module.

## 7.3 `cmd_block()`

```c
static void cmd_block(const char *args);
```

Command:

```text
block <name>
```

Moves a user PCB into the blocked state.

The command rejects:

- Unknown processes
- System processes
- Processes already blocked

The PCB is removed from its current queue before its state changes and then reinserted into the correct blocked queue.

## 7.4 `cmd_unblock()`

```c
static void cmd_unblock(const char *args);
```

Command:

```text
unblock <name>
```

Changes a blocked PCB to `READY`.

Its suspension status does not change.

## 7.5 `cmd_suspend()`

```c
static void cmd_suspend(const char *args);
```

Command:

```text
suspend <name>
```

Suspends a user PCB.

Its execution state remains unchanged.

For example:

```text
READY -> SUSPENDED READY
BLOCKED -> SUSPENDED BLOCKED
```

## 7.6 `cmd_resume()`

```c
static void cmd_resume(const char *args);
```

Command:

```text
resume <name>
```

Resumes a suspended PCB.

Its execution state remains unchanged.

## 7.7 `cmd_set_priority()`

```c
static void cmd_set_priority(const char *args);
```

Command:

```text
set priority <name> <priority>
```

Changes the priority of a user PCB.

Priority must be between `0` and `9`.

Because ready queues are priority ordered, the PCB is removed before its priority changes and reinserted afterward.

System-process priorities cannot be changed through this command.

## 7.8 `cmd_show_pcb()`

```c
static void cmd_show_pcb(const char *args);
```

Command:

```text
show pcb <name>
```

Displays one PCB.

Example output:

```text
Name: test1
Class: User
State: Ready
Suspended: No
Priority: 2
```

## 7.9 `cmd_show_ready()`

```c
static void cmd_show_ready(void);
```

Command:

```text
show ready
```

Displays PCBs in both the ready and suspended-ready queues.

## 7.10 `cmd_show_blocked()`

```c
static void cmd_show_blocked(void);
```

Command:

```text
show blocked
```

Displays PCBs in both the blocked and suspended-blocked queues.

## 7.11 `cmd_show_all()`

```c
static void cmd_show_all(void);
```

Command:

```text
show all
```

Displays all currently queued PCBs.

---

# 8. System Commands

## 8.1 `cmd_version()`

```c
static void cmd_version(void);
```

Displays the current MPX version and compiler-generated build date and time.

## 8.2 `cmd_get_time()`

```c
static void cmd_get_time(void);
```

Reads the RTC and displays the current time.

## 8.3 `cmd_set_time()`

```c
static void cmd_set_time(const char *args);
```

Command:

```text
set time hh:mm:ss
```

Validates the supplied time and passes it to `rtc_set_time()`.

## 8.4 `cmd_get_date()`

```c
static void cmd_get_date(void);
```

Reads and displays the current RTC date.

## 8.5 `cmd_set_date()`

```c
static void cmd_set_date(const char *args);
```

Command:

```text
set date mm/dd/yy
```

Validates the date before passing it to `rtc_set_date()`.

## 8.6 `cmd_help()`

```c
static void cmd_help(const char *args);
```

Commands:

```text
help
help <command>
```

`help` displays all available MPX commands.

`help <command>` displays detailed usage information for a specific command.

## 8.7 `cmd_shutdown()`

```c
static int cmd_shutdown(void);
```

Requests confirmation before shutting down MPX.

Return:

- `1` — Shutdown confirmed.
- `0` — Shutdown cancelled.

---

# 9. Command Handler Internal Helpers

## `print()`

```c
static void print(const char *s);
```

Writes a null-terminated string to COM1 using `sys_req()`.

## `print_int()`

```c
static void print_int(int value);
```

Converts an integer to decimal output.

Used when displaying PCB priorities.

## `put_two_digits()`

```c
static void put_two_digits(char *buf, int value);
```

Converts a value into two zero-padded ASCII digits.

## `match()`

```c
static const char *match(const char *line, const char *prefix);
```

Checks whether a command line begins with a specified command and returns the remaining arguments.

## `parse_numbers()`

```c
static int parse_numbers(const char *s, int *out, int n);
```

Extracts the requested number of non-negative integers from a string.

## `parse_one_number()`

```c
static int parse_one_number(const char *s, int *value);
```

Parses exactly one non-negative integer.

## `class_name()`

```c
static const char *class_name(int class);
```

Returns the printable process class.

## `state_name()`

```c
static const char *state_name(int state);
```

Returns:

```text
Ready
Running
Blocked
Unknown
```

depending on the supplied state.

## `show_pcb()`

```c
static void show_pcb(struct pcb *p);
```

Displays the name, class, state, suspension status, and priority of a PCB.

## `is_leap_year()`

```c
static int is_leap_year(int full_year);
```

Determines whether a year is a leap year.

## `days_in_month()`

```c
static int days_in_month(int month, int year);
```

Returns the number of days in the requested month and handles leap years for February.

---

# 10. Important Data Types and Hardware Constants

## 10.1 `device`

Defined in:

```text
include/mpx/device.h
```

The available serial devices are:

```text
COM1 = 0x3F8
COM2 = 0x2F8
COM3 = 0x3E8
COM4 = 0x2E8
```

## 10.2 UART Registers

The UART register enumeration in `kernel/serial.c` includes:

- `RBR` — Receive Buffer Register
- `THR` — Transmitter Holding Register
- `IER` — Interrupt Enable Register
- `IIR` — Interrupt Identification Register
- `FCR` — FIFO Control Register
- `LCR` — Line Control Register
- `MCR` — Modem Control Register
- `LSR` — Line Status Register
- `MSR` — Modem Status Register
- `SCR` — Scratch Register

Some registers share offsets because their purpose depends on whether the UART is being read, written, or configured.

## 10.3 RTC Ports

```text
RTC_INDEX = 0x70
RTC_DATA  = 0x71
```

These ports are used to select and access CMOS RTC registers.

---

# 11. External MPX Interfaces

Several existing MPX interfaces are used by the current implementation.

## `sys_req()`

Used by the command handler for terminal input and output through COM1.

## `sys_alloc_mem()`

```c
void *sys_alloc_mem(size_t size);
```

Allocates dynamic memory.

The PCB subsystem uses it to allocate:

- PCB structures
- Process stacks

Until the later heap module is implemented, allocation falls back to the kernel's primitive `kmalloc()` implementation.

## `sys_free_mem()`

```c
int sys_free_mem(void *ptr);
```

Provides the interface for freeing dynamically allocated memory.

Actual memory reclamation depends on a free function being installed through:

```c
sys_set_heap_functions()
```

That heap-management functionality is implemented in a later MPX module.

## `inb()`

Reads a byte from an I/O port.

## `outb()`

Writes a byte to an I/O port.

## String Functions

The implementation also uses MPX string functions such as:

```text
memset()
strlen()
strcmp()
```

These are used for PCB initialization, process-name validation, and name comparisons.

---

# 12. Error Handling

The MPX implementation performs validation at both the command and PCB levels.

Serial functions return error values when invalid devices or buffers are supplied.

RTC commands validate time and date values before writing to the hardware.

PCB creation validates:

- Process name
- Process class
- Priority
- Duplicate names
- Memory allocation

Process-management commands verify that the requested PCB exists and that the requested operation is valid.

System processes are protected from operations that should only apply to user processes.

The PCB `queued` field prevents a PCB from being inserted into a queue more than once and prevents `pcb_free()` from attempting to free a PCB that is still queued.

Commands that change a PCB's state, suspension status, or priority follow this sequence:

```text
pcb_remove()
      ↓
modify PCB
      ↓
pcb_insert()
```

This ensures that the PCB is always placed into the queue corresponding to its current attributes.

At the current R2 stage, PCB memory cannot yet be fully reclaimed because the custom heap free implementation is part of a later module. Process deletion therefore removes the process from MPX's queues, while full dynamic-memory reclamation will become available when heap management is implemented.

The command handler also provides specific error messages for invalid arguments, invalid operations, missing processes, and unknown commands.