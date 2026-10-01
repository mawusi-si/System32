# MPX R2 Programmer's Manual

## 1. Introduction

This manual covers the functions, internal helpers, and data types we wrote for MPX Module R2.

R2 adds Process Control Blocks (PCBs) and process management to MPX. It has three main parts:

* The PCB data structures and constants in `include/mpx/pcb.h`
* The PCB subsystem and its queues in `kernel/pcb.c`
* The process-management commands in `user/command_handler.c`

The R1 serial and real-time clock modules didn't change in R2. They're covered in the R1 Programmer's Manual.

---

## 2. Data Structures — `include/mpx/pcb.h`

### 2.1 `struct pcb`

```c
struct pcb{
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

Each process is one `struct pcb`. The fields are:

* `name` — Null-terminated process name. The array is `PCB_NAME_LENGTH` (`9`) bytes, so names can be up to 8 characters.
* `class` — Process class, `USER_PROCESS` or `SYSTEM_PROCESS`.
* `priority` — Priority from `0` to `9`. `0` is the highest.
* `state` — Execution state, `READY`, `RUNNING`, or `BLOCKED`.
* `suspended` — Dispatching state, `NOT_SUSPENDED` or `SUSPENDED`.
* `stack` — Base address of the process stack, `PCB_STACK_SIZE` bytes from `sys_alloc_mem()`.
* `stack_pointer` — Current top of the stack. Starts at `stack + PCB_STACK_SIZE - sizeof(void *)`.
* `prev` — Previous PCB in its queue, or `NULL` at the head.
* `next` — Next PCB in its queue, or `NULL` at the tail.
* `queued` — `1` while the PCB is in a queue, `0` otherwise. This stops a PCB from being inserted twice or freed while it's still queued.

### 2.2 Process Class Constants

* `USER_PROCESS` — `0`, an application process.
* `SYSTEM_PROCESS` — `1`, a system process. The command handler won't let you delete, block, or suspend system processes, or change their priority.

### 2.3 Execution State Constants

* `READY` — `0`, the process can run.
* `RUNNING` — `1`, the process is running. This is for later modules. Nothing in R2 sets a PCB to this state, and `pcb_insert()` won't queue a `RUNNING` PCB.
* `BLOCKED` — `2`, the process is waiting and can't run.

### 2.4 Dispatching State Constants

* `NOT_SUSPENDED` — `0`, the process isn't suspended.
* `SUSPENDED` — `1`, the process is suspended.

### 2.5 Size Constants

* `PCB_NAME_LENGTH` — `9`, size of the `name` array including the null terminator (8 usable characters).
* `PCB_STACK_SIZE` — `1024`, size in bytes of each process stack.

---

## 3. PCB Subsystem — `kernel/pcb.c`

This module allocates, sets up, finds, queues, and frees PCBs.

### 3.1 Queues

PCBs are kept in four doubly linked queues. Each queue has a head and tail pointer. They're all `static` in `kernel/pcb.c` and start as `NULL`:

```c
static struct pcb *ready_head = NULL;
static struct pcb *ready_tail = NULL;

static struct pcb *blocked_head = NULL;
static struct pcb *blocked_tail = NULL;

static struct pcb *suspended_ready_head = NULL;
static struct pcb *suspended_ready_tail = NULL;

static struct pcb *suspended_blocked_head = NULL;
static struct pcb *suspended_blocked_tail = NULL;
```

Which queue a PCB goes in depends on its `state` and `suspended` fields:

* Ready queue — `state == READY` and `suspended == NOT_SUSPENDED`.
* Blocked queue — `state == BLOCKED` and `suspended == NOT_SUSPENDED`.
* Suspended ready queue — `state == READY` and `suspended == SUSPENDED`.
* Suspended blocked queue — `state == BLOCKED` and `suspended == SUSPENDED`.

Ordering:

* The ready and suspended ready queues are priority queues, sorted by `priority` from low to high (`0` first). PCBs with the same priority stay in FIFO order, so a new PCB goes after all existing PCBs with that priority.
* The blocked and suspended blocked queues are FIFO. New PCBs always go at the tail.

Since the queue is picked from the PCB's fields, any code that changes `state`, `suspended`, or `priority` has to call `pcb_remove()` before the change and `pcb_insert()` after.

### 3.2 `pcb_allocate()`

```c
struct pcb *pcb_allocate(void);
```

**Purpose:** Allocates a PCB and its stack.

**Parameters:** None.

**Return:**

* Pointer to the new PCB.
* `NULL` — Couldn't allocate memory for the PCB or its stack.

Allocates a `struct pcb` with `sys_alloc_mem()` and zeroes it with `memset()`. Then it allocates a `PCB_STACK_SIZE`-byte stack and zeroes that too. If the stack allocation fails, it frees the PCB with `sys_free_mem()` and returns `NULL`.

If it works, `stack_pointer` is set to `stack + PCB_STACK_SIZE - sizeof(void *)` and the PCB gets the defaults `class = USER_PROCESS`, `priority = 0`, `state = READY`, `suspended = NOT_SUSPENDED`, and `queued = 0`. The name is left empty and the PCB isn't put in a queue.

### 3.3 `pcb_free()`

```c
int pcb_free(struct pcb *pcb);
```

**Purpose:** Frees a PCB and its stack.

**Parameters:**

* `pcb` — PCB to free. It can't be in a queue.

**Return:**

* `0` — The stack and the PCB were both freed.
* `-1` — `pcb` is `NULL`, the PCB is still queued, or one of the `sys_free_mem()` calls failed.

It won't free a PCB that has `queued` set, so call `pcb_remove()` first. Otherwise it calls `sys_free_mem()` on the stack and then on the PCB. It still tries the second free if the first one fails, so it frees as much as it can.

`sys_free_mem()` doesn't have a real heap until R5. Until a free function is installed with `sys_set_heap_functions()`, it returns `-1`, so right now `pcb_free()` returns `-1` for every PCB. Callers should expect that for now.

### 3.4 `pcb_setup()`

```c
struct pcb *pcb_setup(const char *name, int class, int priority);
```

**Purpose:** Allocates and sets up a new PCB.

**Parameters:**

* `name` — Process name, 1 to 8 characters.
* `class` — `USER_PROCESS` or `SYSTEM_PROCESS`.
* `priority` — Priority from `0` to `9`.

**Return:**

* Pointer to the new PCB.
* `NULL` — Bad argument, duplicate name, or allocation failed.

Returns `NULL` if `name` is `NULL` or empty, if `strlen(name)` is `PCB_NAME_LENGTH` or more, if `class` isn't `USER_PROCESS` or `SYSTEM_PROCESS`, if `priority` isn't in `0`–`9`, or if `pcb_find()` already finds a PCB with that name.

Otherwise it calls `pcb_allocate()`, copies the name with `copy_name()`, and sets `class`, `priority`, `state = READY`, and `suspended = NOT_SUSPENDED`.

The new PCB is **not** put in a queue. The caller has to call `pcb_insert()`.

### 3.5 `pcb_find()`

```c
struct pcb *pcb_find(const char *name);
```

**Purpose:** Searches all the queues for a PCB with the given name.

**Parameters:**

* `name` — Process name to look for.

**Return:**

* Pointer to the matching PCB.
* `NULL` — `name` is `NULL` or no queued PCB has that name.

It searches ready, blocked, suspended ready, then suspended blocked. Names are compared with `strcmp()`, so the match is exact and case-sensitive. A PCB that isn't in a queue can't be found.

### 3.6 `pcb_insert()`

```c
void pcb_insert(struct pcb *pcb);
```

**Purpose:** Puts a PCB in the queue that matches its state and suspended status.

**Parameters:**

* `pcb` — PCB to insert.

**Return:** None.

Does nothing if `pcb` is `NULL`, if the PCB is already queued, or if `get_head()` / `get_tail()` return `NULL` (the state isn't `READY` or `BLOCKED`).

`BLOCKED` PCBs are added with `insert_blocked_queue()` (FIFO). `READY` PCBs are added with `insert_ready_queue()` (priority order). After inserting, `queued` is set to `1`.

### 3.7 `pcb_remove()`

```c
int pcb_remove(struct pcb *pcb);
```

**Purpose:** Takes a PCB out of the queue it's in.

**Parameters:**

* `pcb` — PCB to remove.

**Return:**

* `0` — Success.
* `-1` — `pcb` is `NULL`, the PCB isn't queued, its state doesn't match a queue, or the PCB wasn't found in the queue picked by its `state` and `suspended` fields.

It finds the queue with `get_head()` and `get_tail()`, walks it from the head to make sure the PCB is there, and unlinks it. If the PCB is at either end, it updates the head or tail pointer. Then it sets the PCB's `prev` and `next` to `NULL` and clears `queued`.

This doesn't free the PCB's memory. Since the queue is picked from the PCB's current fields, you have to call `pcb_remove()` before changing `state` or `suspended`.

### 3.8 Queue Access Functions

```c
struct pcb *pcb_ready_head(void);
struct pcb *pcb_blocked_head(void);
struct pcb *pcb_suspended_ready_head(void);
struct pcb *pcb_suspended_blocked_head(void);
```

**Purpose:** Return the head of each queue so code outside `kernel/pcb.c` can walk through it.

**Parameters:** None.

**Return:**

* Head PCB of the ready, blocked, suspended ready, or suspended blocked queue.
* `NULL` — The queue is empty.

The command handler follows the `next` pointers from these heads to print PCBs. Only change the queues through `pcb_insert()` and `pcb_remove()`.

### 3.9 PCB Internal Helpers

#### `copy_name()`

```c
static void copy_name(char *destination, const char *source);
```

Copies up to `PCB_NAME_LENGTH - 1` characters from `source` into `destination` and adds a null terminator.

#### `get_head()`

```c
static struct pcb **get_head(struct pcb *p);
```

Returns the address of the head pointer for the queue that matches `p->state` and `p->suspended`.

**Return:**

* `&ready_head`, `&blocked_head`, `&suspended_ready_head`, or `&suspended_blocked_head`.
* `NULL` — The state isn't `READY` or `BLOCKED`.

#### `get_tail()`

```c
static struct pcb **get_tail(struct pcb *p);
```

Returns the address of the tail pointer for the queue that matches `p->state` and `p->suspended`.

**Return:**

* `&ready_tail`, `&blocked_tail`, `&suspended_ready_tail`, or `&suspended_blocked_tail`.
* `NULL` — The state isn't `READY` or `BLOCKED`.

#### `insert_ready_queue()`

```c
static void insert_ready_queue(struct pcb *p,
                               struct pcb **head,
                               struct pcb **tail);
```

Inserts `p` into a priority-ordered queue. It walks from the head past every PCB with priority less than or equal to `p->priority`, then puts `p` before the first PCB with a bigger value. That way `p` can end up at the head, middle, or tail, and PCBs with the same priority stay FIFO. Used for both the ready and suspended ready queues.

#### `insert_blocked_queue()`

```c
static void insert_blocked_queue(struct pcb *p,
                                 struct pcb **head,
                                 struct pcb **tail);
```

Adds `p` to the tail of a FIFO queue. If the queue is empty, `p` is also the head. Used for both the blocked and suspended blocked queues.

---

## 4. Command Handler — `user/command_handler.c`

The command handler is the main MPX user interface and runs the built-in commands. R2 adds the process commands and sets `VERSION` to `"R2 1.0"`.

### 4.1 `command_handler()`

```c
void command_handler(void);
```

**Purpose:** Runs the main MPX command loop.

**Parameters:** None.

**Return:** None during normal use. It only returns after the user confirms shutdown.

It prints the welcome message, shows the `MPX>` prompt, reads input with `sys_req()`, figures out the command with `match()`, and calls the right command function.

R2 adds `create`, `delete`, `block`, `unblock`, `suspend`, `resume`, `set priority`, `show pcb`, `show ready`, `show blocked`, and `show all`. Commands that take arguments get the text after the command word, with leading spaces removed.

### 4.2 R2 Command Functions

#### `cmd_create()`

```c
static void cmd_create(const char *args);
```

Creates a PCB from `create <name> <class> <priority>`.

It copies up to `PCB_NAME_LENGTH - 1` non-space characters into a local name buffer. The next token has to be exactly `0` (`USER_PROCESS`) or `1` (`SYSTEM_PROCESS`), or it prints the class error. The rest of the line goes through `parse_one_number()`, and if the priority is missing or bad it prints the usage message.

Then it checks the priority range, uses `pcb_find()` to reject duplicate names, and calls `pcb_setup()` to make the PCB. If `pcb_setup()` returns `NULL`, it prints an error. Otherwise it inserts the PCB with `pcb_insert()`.

Messages:

* `Error: class must be 0 (User) or 1 (System).`
* `Usage: create <name> <class> <priority>`
* `Error: priority must be between 0 and 9.`
* `Error: a process with that name already exists.`
* `Error: could not create PCB.`
* `PCB created successfully.`

Names longer than 8 characters aren't rejected directly. The extra characters are left where the class should be, which usually gives the class error.

#### `cmd_delete()`

```c
static void cmd_delete(const char *args);
```

Deletes a user PCB. Prints the usage message if there's no name, looks up the PCB with `pcb_find()`, rejects `SYSTEM_PROCESS` PCBs, and removes the PCB with `pcb_remove()`.

Once it's removed, the PCB isn't in any queue, so the process counts as deleted. Then it calls `pcb_free()` as a best effort. The return value is ignored because `sys_free_mem()` has no heap until R5 and always fails right now. So the memory leaks for now, but the success message still prints.

Messages:

* `Usage: delete <name>`
* `Error: process not found.`
* `Error: system processes cannot be deleted.`
* `Error: could not remove PCB from its queue.`
* `PCB deleted successfully.`

#### `cmd_block()`

```c
static void cmd_block(const char *args);
```

Moves a user PCB to `BLOCKED`. Looks up the PCB, rejects `SYSTEM_PROCESS` PCBs and ones that are already `BLOCKED`, calls `pcb_remove()`, sets `state = BLOCKED`, and calls `pcb_insert()`. `suspended` isn't changed.

Messages:

* `Error: process not found.`
* `Error: system process cannot be blocked.`
* `Error: process is already blocked.`
* `Error: could not remove PCB from its queue.`
* `PCB blocked successfully.`

#### `cmd_unblock()`

```c
static void cmd_unblock(const char *args);
```

Moves a blocked PCB to `READY`. Looks up the PCB, rejects ones that aren't `BLOCKED`, calls `pcb_remove()`, sets `state = READY`, and calls `pcb_insert()`. `suspended` isn't changed.

Messages:

* `Error: process not found.`
* `Error: process is not blocked.`
* `Error: could not remove PCB from its queue.`
* `PCB unblocked successfully.`

#### `cmd_suspend()`

```c
static void cmd_suspend(const char *args);
```

Suspends a user PCB. Looks up the PCB, rejects `SYSTEM_PROCESS` PCBs and ones that are already `SUSPENDED`, calls `pcb_remove()`, sets `suspended = SUSPENDED`, and calls `pcb_insert()`. `state` isn't changed.

Messages:

* `Error: process not found.`
* `Error: system processes cannot be suspended.`
* `Error: process is already suspended.`
* `Error: could not remove PCB from its queue.`
* `PCB suspended successfully.`

#### `cmd_resume()`

```c
static void cmd_resume(const char *args);
```

Resumes a suspended PCB. Looks up the PCB, rejects ones that aren't `SUSPENDED`, calls `pcb_remove()`, sets `suspended = NOT_SUSPENDED`, and calls `pcb_insert()`. `state` isn't changed.

Messages:

* `Error: process not found.`
* `Error: process is not suspended.`
* `Error: could not remove PCB from its queue.`
* `PCB resumed successfully.`

#### `cmd_set_priority()`

```c
static void cmd_set_priority(const char *args);
```

Changes a user PCB's priority from `set priority <name> <priority>`.

It copies up to `PCB_NAME_LENGTH - 1` non-space characters as the name and parses the rest with `parse_one_number()`. The priority is checked before the name is looked up. Then it rejects unknown and `SYSTEM_PROCESS` PCBs, calls `pcb_remove()`, sets the new priority, and calls `pcb_insert()`, which puts the PCB after any PCBs with the same priority.

Messages:

* `Usage: set priority <name> <priority>`
* `Error: priority must be between 0 and 9.`
* `Error: process not found.`
* `Error: system process priority cannot be changed.`
* `Error: could not remove PCB from its queue.`
* `PCB priority changed successfully.`

#### `cmd_show_pcb()`

```c
static void cmd_show_pcb(const char *args);
```

Finds one PCB with `pcb_find()` and prints it with `show_pcb()`. Prints `Error: process not found.` if there's no PCB with that name.

#### `cmd_show_ready()`

```c
static void cmd_show_ready(void);
```

Prints every PCB in the ready queue, then every PCB in the suspended ready queue. Prints nothing if both are empty.

#### `cmd_show_blocked()`

```c
static void cmd_show_blocked(void);
```

Prints every PCB in the blocked queue, then every PCB in the suspended blocked queue. Prints nothing if both are empty.

#### `cmd_show_all()`

```c
static void cmd_show_all(void);
```

Prints every PCB in the ready, blocked, suspended ready, and suspended blocked queues, in that order. Prints nothing if they're all empty.

### 4.3 Carried-Over Command Functions

#### `cmd_version()`

```c
static void cmd_version(void);
```

Prints the MPX version (`R2 1.0`) and the build date and time from the compiler.

#### `cmd_get_time()`

```c
static void cmd_get_time(void);
```

Calls `rtc_get_time()` and prints the time as `hh:mm:ss`.

#### `cmd_get_date()`

```c
static void cmd_get_date(void);
```

Calls `rtc_get_date()` and prints the date as `mm/dd/yyyy`.

#### `cmd_set_time()`

```c
static void cmd_set_time(const char *args);
```

Parses three numbers, checks the hour, minute, and second ranges, and calls `rtc_set_time()`.

#### `cmd_set_date()`

```c
static void cmd_set_date(const char *args);
```

Parses three numbers, checks the date, and calls `rtc_set_date()`.

#### `cmd_help()`

```c
static void cmd_help(const char *args);
```

Prints the full command list, or detailed help for a known command. In R2, both include the process commands.

#### `cmd_shutdown()`

```c
static int cmd_shutdown(void);
```

Asks the user to confirm shutdown.

**Return:**

* `1` — Shutdown confirmed.
* `0` — Shutdown cancelled.

### 4.4 Command Handler Internal Helpers

#### `print()`

```c
static void print(const char *s);
```

Writes a null-terminated string to COM1 with `sys_req()`.

#### `print_int()`

```c
static void print_int(int value);
```

Writes an integer in decimal using `print()`. Negative numbers get a leading `-`. Used to print PCB priorities.

#### `put_two_digits()`

```c
static void put_two_digits(char *buf, int value);
```

Turns a value into two zero-padded ASCII digits.

#### `match()`

```c
static const char *match(const char *line, const char *prefix);
```

Checks if a command line starts with a given whole command word and returns a pointer to the rest of the arguments.

#### `parse_numbers()`

```c
static int parse_numbers(const char *s, int *out, int n);
```

Pulls exactly `n` non-negative integers out of a string.

**Return:**

* `1` — Found the right number of values.
* `0` — Wrong number of values.

Non-digit characters count as separators.

#### `parse_one_number()`

```c
static int parse_one_number(const char *s, int *value);
```

Parses one non-negative integer that makes up the whole string, not counting leading and trailing spaces.

**Return:**

* `1` — Found a number and stored it in `value`.
* `0` — No digits, or there's other stuff after the number. `value` isn't changed.

Unlike `parse_numbers()`, other characters don't count as separators, so input like `-1`, `5x`, or `3 4` gets rejected.

#### `class_name()`

```c
static const char *class_name(int class);
```

Returns `"System"` for `SYSTEM_PROCESS` and `"User"` for anything else.

#### `state_name()`

```c
static const char *state_name(int state);
```

Returns `"Ready"`, `"Running"`, or `"Blocked"` for the matching state, or `"Unknown"` for anything else.

#### `show_pcb()`

```c
static void show_pcb(struct pcb *p);
```

Prints one PCB as five lines and then a blank line:

```
Name: <name>
Class: <User|System>
State: <Ready|Running|Blocked>
Suspended: <Yes|No>
Priority: <0-9>
```

Does nothing if `p` is `NULL`.

#### `is_leap_year()`

```c
static int is_leap_year(int full_year);
```

Checks if a year is a leap year using the normal Gregorian rule.

#### `days_in_month()`

```c
static int days_in_month(int month, int year);
```

Returns how many days are in a month, with leap years handled for February.

---

## 5. External MPX Interfaces

R2 uses these existing MPX interfaces but didn't add them.

### `sys_alloc_mem()`

```c
void *sys_alloc_mem(size_t size);
```

Declared in `include/memory.h`. Allocates `size` bytes and returns `NULL` on error. Until there's a heap in R5, it falls back to the kernel's `kmalloc()`. `pcb_allocate()` uses it for the PCB and its stack.

### `sys_free_mem()`

```c
int sys_free_mem(void *ptr);
```

Declared in `include/memory.h`. Returns `0` on success and non-zero on error. Until a free function is installed with `sys_set_heap_functions()` in R5, it does nothing and returns `-1`. Used by `pcb_allocate()` and `pcb_free()`.

### `memset()`, `strlen()`, and `strcmp()`

From the MPX `string.h` library. Used to zero new PCBs and stacks, check name lengths, and compare names.

### `sys_req()`

The command handler uses this to read input and write output through COM1.

---

## 6. Error Handling

PCB functions that return a pointer (`pcb_allocate()`, `pcb_setup()`, `pcb_find()`) return `NULL` if they fail. PCB functions that return an `int` (`pcb_free()`, `pcb_remove()`) return `0` on success and `-1` on failure. `pcb_insert()` doesn't return anything and just ignores a `NULL` PCB, a PCB that's already queued, or a PCB whose state doesn't match a queue.

The `queued` flag keeps the queues safe: a PCB can't be inserted twice, and `pcb_free()` won't free a PCB that's still in a queue.

Right now `pcb_free()` always returns `-1` because `sys_free_mem()` has no heap until R5. `cmd_delete()` treats the free as best effort and ignores the result, so deleting works as long as the process gets removed from its queue. The memory just leaks until R5.

The command handler checks all the process command arguments before calling the PCB functions. It checks the class, the priority range, whether the name is unique, whether the process exists, whether it's a system process, and whether it's already in the requested state. Each case has its own error message.

Every command that changes a PCB calls `pcb_remove()` before changing `state`, `suspended`, or `priority`, and calls `pcb_insert()` after. If `pcb_remove()` fails, the command prints `Error: could not remove PCB from its queue.` and doesn't change the PCB.

The command handler also prints an error for unknown commands, and the R1 time and date commands still have their R1 usage and range errors.
