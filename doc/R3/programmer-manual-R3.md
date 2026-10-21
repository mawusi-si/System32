# MPX R3 Programmer's Manual

## 1. Introduction

This manual covers the functions, data structures, and internal operations used for MPX Module R3.

R3 adds process dispatching and cooperative multitasking to the process management system developed in R2. In R2, processes could be created, stored in queues, and managed through commands, but they did not execute any code.

R3 allows processes to execute, give up the CPU, resume where they stopped, and terminate. It introduces context switching, an interrupt service routine, and a dispatcher that selects the next process to run.

The main components are:

- `include/mpx/pcb.h` — Defines the PCB structures, process information, and CPU execution context.
- `kernel/pcb.c` — Manages PCBs, stacks, and process queues.
- `kernel/sys_call_isr.s` — Handles the system call interrupt in assembly.
- `kernel/sys_call.c` — Implements the dispatching logic.
- `user/command_handler.c` — Adds commands for loading and executing processes.
- `user/core.c` — Provides the R3 test process functions.

R3 builds on the existing R1 and R2 modules. The serial I/O, real-time clock, and original process management commands continue to be used.

---

## 2. Data Structures

### 2.1 `struct pcb` — `include/mpx/pcb.h`

Each process is represented by a Process Control Block (PCB).

The PCB stores the information needed to identify, manage, and execute a process.

The important fields include:

- `name` — Unique process name, up to 8 characters.
- `class` — User or System process.
- `priority` — Process priority from 0 to 9.
- `state` — READY, RUNNING, or BLOCKED.
- `suspended` — Indicates whether the process is suspended.
- `stack` — Base address of the process stack.
- `stack_pointer` — Saved stack position used when restoring execution.
- `prev` — Previous PCB in a queue.
- `next` — Next PCB in a queue.
- `queued` — Indicates whether the PCB is currently in a queue.

R3 uses the PCB's stack information to save and restore a process's execution context.

When a process gives up the CPU, its saved stack pointer allows the dispatcher to resume that process later.

### 2.2 Process State Constants

The process states remain:

- `READY` — The process is available for execution.
- `RUNNING` — The process currently has the CPU.
- `BLOCKED` — The process cannot execute until it is unblocked.

Unlike R2, R3 actively uses the RUNNING state because processes can now execute.

### 2.3 Suspended Status Constants

- `NOT_SUSPENDED` — The process is eligible for dispatch if it is Ready.
- `SUSPENDED` — The process cannot execute until it is resumed.

Suspension is separate from the execution state.

A process can be Ready and suspended at the same time.

### 2.4 `struct context` — `include/mpx/pcb.h`

R3 introduces a context structure to store the CPU register values needed to restore a process.

The context includes:

- General-purpose registers: EAX, EBX, ECX, EDX, ESI, EDI, and EBP.
- Stack pointer: ESP.
- Instruction pointer: EIP.
- Status register: EFLAGS.
- Segment registers: CS, DS, ES, FS, GS, and SS.

These values represent the CPU state associated with a process.

When the operating system switches processes, it saves the current context and restores the saved context of the next process.

### 2.5 Initial Process Context

Every new executable process needs an initial context placed on its stack.

The R3 initialization requirements are:

- CS = `0x08`.
- DS, ES, FS, GS, and SS = `0x10`.
- EIP = Address of the process function.
- EFLAGS = `0x0202`.
- EBP = Bottom of the allocated PCB stack.
- ESP = Top of the allocated PCB stack.
- Remaining general-purpose registers = `0`.

The saved stack pointer must be positioned so the interrupt handler can restore the context correctly.

This allows the dispatcher to start a process as though its context had already been saved.

---

## 3. PCB Subsystem — `kernel/pcb.c`

R3 continues using the PCB subsystem created in R2.

The subsystem is responsible for allocating PCBs, initializing them, placing them in queues, and removing them when needed.

### 3.1 Process Queues

The four queues remain:

- Ready queue.
- Blocked queue.
- Suspended Ready queue.
- Suspended Blocked queue.

The Ready queue is organized by priority, with lower priority numbers appearing first.

Processes with the same priority are placed in FIFO order.

Blocked and suspended processes are not eligible for execution.

The dispatcher selects an eligible process from the Ready queue.

### 3.2 `pcb_allocate()`

```c
struct pcb *pcb_allocate(void);
```

**Purpose:** Allocates memory for a PCB and its process stack.

**Parameters:** None.

**Return:**

- Pointer to the allocated PCB on success.
- `NULL` if allocation fails.

The function initializes the PCB fields and allocates memory for the stack.

R3 requires enough stack space to hold the process context in addition to its normal execution data.

### 3.3 `pcb_setup()`

```c
struct pcb *pcb_setup(const char *name, int class, int priority);
```

**Purpose:** Creates and initializes a PCB with the given process information.

**Parameters:**

- `name` — Unique process name.
- `class` — User or System process.
- `priority` — Priority between 0 and 9.

**Return:**

- Pointer to the initialized PCB.
- `NULL` if validation or allocation fails.

The function validates the parameters, allocates a PCB, and initializes the process information.

An executable R3 process also requires an initialized execution context before it can be dispatched.

The caller places the completed PCB into the appropriate process queue.

### 3.4 `pcb_find()`

```c
struct pcb *pcb_find(const char *name);
```

**Purpose:** Searches the process queues for a PCB with the specified name.

**Parameters:**

- `name` — Process name to search for.

**Return:**

- Pointer to the matching PCB.
- `NULL` if the PCB cannot be found.

R3 uses this function when performing process management operations.

### 3.5 `pcb_insert()`

```c
void pcb_insert(struct pcb *pcb);
```

**Purpose:** Inserts a PCB into the queue matching its state and suspended status.

**Parameters:**

- `pcb` — PCB to insert.

**Return:** None.

Ready processes are inserted according to priority.

When a running process yields, the dispatcher can return it to the Ready queue through this function.

### 3.6 `pcb_remove()`

```c
int pcb_remove(struct pcb *pcb);
```

**Purpose:** Removes a PCB from its current queue.

**Parameters:**

- `pcb` — PCB to remove.

**Return:**

- `0` — Success.
- `-1` — Removal failed.

The dispatcher uses queue removal when selecting the next process to execute.

Removing the PCB ensures that a running process is not simultaneously stored in the Ready queue.

### 3.7 `pcb_free()`

```c
int pcb_free(struct pcb *pcb);
```

**Purpose:** Releases the resources belonging to a PCB.

**Parameters:**

- `pcb` — PCB to free.

**Return:**

- `0` — Resources freed successfully.
- `-1` — Invalid PCB or memory-release failure.

When a process exits, its PCB is removed from process management and the kernel attempts to release its resources.

R3 still uses the memory-management interfaces from the earlier modules. Full heap management is introduced in R5.

---

## 4. System Call Interrupt — `kernel/sys_call_isr.s`

R3 introduces an assembly interrupt handler for process context switching.

### 4.1 `sys_call_isr`

**Purpose:** Saves the current CPU context, calls the C dispatcher, and restores the context of the selected process.

The interrupt handler is invoked through the system call interrupt.

The main operations are:

1. The CPU automatically saves EFLAGS, CS, and EIP when the interrupt occurs.
2. The interrupt handler saves the remaining required registers.
3. The handler passes a pointer to the saved context to the C dispatcher.
4. The dispatcher selects which process should execute next.
5. The handler updates the stack pointer using the context returned by the dispatcher.
6. The saved registers are restored.
7. The handler returns using `iret`.

The `iret` instruction is required because it restores the execution state saved by the interrupt.

A normal `ret` instruction would not restore the complete interrupt return state.

### 4.2 Assembly Instructions

The assembly implementation uses instructions associated with context saving and restoration.

Important instructions include:

- `push` — Places a register or value on the stack.
- `pop` — Removes a saved value from the stack.
- `pushad` — Saves the general-purpose registers.
- `popad` — Restores the general-purpose registers.
- `mov` — Copies register or memory values.
- `call` — Calls the C dispatching function.
- `iret` — Returns from the interrupt and restores interrupted execution.

The order of saving and restoring registers must match the context structure.

An incorrect register order can cause invalid execution or a system crash.

---

## 5. Dispatcher — `kernel/sys_call.c`

The dispatcher is responsible for switching between processes.

It works with the interrupt handler, PCBs, and Ready queue.

### 5.1 `sys_call()`

```c
struct context *sys_call(struct context *current_context);
```

**Purpose:** Handles system call operations and chooses which process context should execute.

**Parameters:**

- `current_context` — Pointer to the CPU context saved when the interrupt occurred.

**Return:**

- Pointer to the context that should be restored by the interrupt handler.

The dispatcher supports two main operations:

- `IDLE` — Give up the CPU.
- `EXIT` — Terminate the current process.

The operation code is passed through the EAX register and can be accessed through the saved context.

The dispatcher maintains information about the currently running process.

It also needs to preserve the original execution context so control can return to the kernel or command handler when no processes remain.

### 5.2 `IDLE` Operation

A process calls:

```c
sys_req(IDLE);
```

**Purpose:** Voluntarily gives up the CPU so another process can execute.

The dispatcher performs the following operations:

1. Checks the Ready queue for an eligible process.
2. Selects the next Ready, non-suspended PCB.
3. Saves the current process context.
4. Moves the current process back to the Ready queue when appropriate.
5. Marks the selected process as Running.
6. Returns the selected process's saved context.

If there are no other eligible processes, execution continues without switching to a different process.

The `IDLE` operation returns `0` to the requesting process.

This operation provides cooperative multitasking.

### 5.3 `EXIT` Operation

A process calls:

```c
sys_req(EXIT);
```

**Purpose:** Terminates the current process and transfers execution to another process or the original context.

The dispatcher:

1. Identifies the currently running process.
2. Removes it from active process management.
3. Attempts to release the PCB resources.
4. Selects the next eligible process.
5. Returns the selected context.

If no eligible processes remain, the dispatcher returns the original saved context.

Unlike `IDLE`, an exiting process does not return to the Ready queue.

### 5.4 Current Process Pointer

The dispatcher maintains a pointer to the currently running PCB.

This pointer is initially `NULL`.

When a process is selected for execution, it becomes the current process.

When the process yields, the dispatcher saves its context and makes it eligible for scheduling again.

When the process exits, it is removed from active process management.

### 5.5 Original Context

R3 saves the original execution context when dispatching begins.

This context allows the system to return to the command handler after the loaded processes finish.

The original context is saved before the first process begins executing.

When no eligible processes remain, the dispatcher can restore it.

This is why the R3 command prompt reappears after all five test processes have terminated.

### 5.6 Invalid Operations

The R3 dispatcher supports `IDLE` and `EXIT`.

If another operation code reaches the dispatcher, it does not switch to a different process and returns an error value of `-1`.

This prevents unsupported operations from causing unintended process switching.

---

## 6. Process Initialization and R3 Test Processes

R3 provides five test process functions through `<processes.h>`.

The process names are:

```text
proc1
proc2
proc3
proc4
proc5
```

Each process executes a function that prints messages and uses system requests to give up the CPU or exit.

### 6.1 Loading a Process

To load an executable process, the system:

1. Creates a PCB using the PCB subsystem.
2. Allocates and prepares its stack.
3. Initializes the process context.
4. Sets the instruction pointer to the process function.
5. Sets its initial state to Ready.
6. Places the PCB into the correct Ready queue.

The dispatcher can then select the process for execution.

### 6.2 Initial Instruction Pointer

The EIP register holds the instruction address where execution should begin or resume.

For a new process, EIP must point to the process function.

When the dispatcher restores the process context, the CPU begins executing that function.

### 6.3 Process Stack

Each process has its own stack.

The stack stores function call information, local data, and the saved execution context.

The PCB's stack pointer identifies the context that should be restored when the process runs.

After a process yields, its stack pointer is updated so it can continue execution later.

### 6.4 R3 Test Process Execution

The R3 test processes use cooperative multitasking.

A process prints an execution message, voluntarily gives up the CPU through `IDLE`, and eventually finishes through `EXIT`.

The dispatcher rotates through the eligible processes according to queue ordering.

The R3 testing output demonstrated processes executing several times before terminating.

---

## 7. Command Handler — `user/command_handler.c`

R3 extends the command handler developed in R1 and R2.

The command handler allows the user to load test processes and start the dispatcher.

### 7.1 `command_handler()`

```c
void command_handler(void);
```

**Purpose:** Runs the main MPX command interface.

**Parameters:** None.

**Return:** Returns after shutdown is confirmed.

The command handler displays the prompt, reads user input, identifies commands, and calls the appropriate command functions.

R3 adds process loading and execution commands while retaining the process management commands from R2.

The original `create` command is disabled because R3 processes require a valid execution context.

### 7.2 `loadr3` Command

**Purpose:** Loads all five R3 test processes.

Usage:

```text
loadr3
```

The command creates PCBs for `proc1` through `proc5`, initializes their execution contexts, and places them in the Ready queue.

The processes are not suspended.

Successful output:

```text
5 R3 process(es) loaded.
```

The processes remain ready until the command handler yields.

### 7.3 `loadr3 suspended` Command

**Purpose:** Loads the five R3 test processes in the suspended state.

Usage:

```text
loadr3 suspended
```

The command initializes the same processes but places them in the suspended Ready queue.

Successful output:

```text
5 R3 process(es) loaded as suspended.
```

The dispatcher does not execute these processes until they are resumed.

### 7.4 `load` Command

**Purpose:** Loads one R3 test process.

Usage:

```text
load <name>
```

The accepted names are `proc1`, `proc2`, `proc3`, `proc4`, and `proc5`.

Example:

```text
load proc1
```

Successful output:

```text
proc1 loaded.
```

This command creates only the requested process rather than loading all five.

### 7.5 `yield` Command

**Purpose:** Transfers control from the command handler to the dispatcher.

Usage:

```text
yield
```

The command issues:

```c
sys_req(IDLE);
```

The dispatcher begins executing ready, non-suspended processes.

When the test processes finish, execution returns to the command handler.

The `yield` command can also be used when no processes are ready. In that case, the command handler continues normally.

### 7.6 `resume all` Command

**Purpose:** Resumes all suspended processes.

Usage:

```text
resume all
```

The command searches the suspended process queues and changes suspended PCBs to the non-suspended state.

The processes retain their Ready or Blocked states.

Example:

```text
5 PCB(s) resumed.
```

Ready processes become eligible for dispatch.

Blocked processes must still be unblocked before executing.

### 7.7 Carried-Over Commands

R3 retains the following process management commands from R2:

- `delete` — Removes a user PCB.
- `block` — Changes a process to Blocked.
- `unblock` — Returns a blocked process to Ready.
- `suspend` — Suspends a process.
- `resume` — Resumes one process.
- `set priority` — Changes a user process's priority.
- `show pcb` — Displays one PCB.
- `show ready` — Displays Ready processes.
- `show blocked` — Displays Blocked processes.
- `show all` — Displays all processes.

The date, time, help, version, and shutdown commands also remain available.

### 7.8 `version` and `help`

The version string is updated to:

```text
R3 1.0
```

The help system includes the new R3 commands and removes the obsolete `create` command.

---

## 8. External MPX Interfaces

R3 uses several existing MPX interfaces.

### 8.1 `sys_req()`

Declared through the MPX system request interface.

The important R3 operations are:

```c
sys_req(IDLE);
sys_req(EXIT);
```

`IDLE` gives up the CPU.

`EXIT` terminates the running process.

These operations invoke the system call mechanism used by the dispatcher.

### 8.2 `sys_alloc_mem()`

```c
void *sys_alloc_mem(size_t size);
```

**Purpose:** Allocates memory for PCBs and process stacks.

**Return:**

- Pointer to allocated memory.
- `NULL` on allocation failure.

R3 continues using the memory allocation interface established in the earlier modules.

### 8.3 `sys_free_mem()`

```c
int sys_free_mem(void *ptr);
```

**Purpose:** Attempts to release allocated memory.

Full heap management is introduced in R5, so memory release is limited in R3.

Removing a terminated process from scheduling is separate from successfully reclaiming its memory.

### 8.4 String Functions

R3 continues using functions from the MPX string library, including:

- `memset()` — Initializes memory.
- `strlen()` — Checks process name length.
- `strcmp()` — Compares process names.

These functions support PCB initialization and command processing.

### 8.5 Serial I/O

The command handler continues using `sys_req()` for serial input and output through COM1.

The R3 test processes also produce output that can be viewed through the MPX interface.

---

## 9. Error Handling

R3 performs parameter validation and process-state checks before carrying out operations.

### 9.1 PCB Allocation Errors

If PCB or stack allocation fails, the operation cannot create a valid process.

Allocation functions return `NULL` on failure.

The command handler should report the loading error instead of inserting an invalid PCB into the queues.

### 9.2 Duplicate Processes

Each process name must be unique.

If a process with the requested name is already loaded, the system must not create another PCB with the same name.

This prevents duplicate process identities.

### 9.3 Invalid Process Names

The R3 `load` command accepts only the available test process names.

Invalid names cannot be mapped to an executable R3 test function.

The command must reject unsupported process names.

### 9.4 Invalid Process State

The dispatcher must not select a Blocked or Suspended process.

Only processes that are Ready and not suspended are eligible for execution.

The process management commands retain the R2 state-validation checks.

### 9.5 Queue Consistency

A PCB must not be stored in more than one queue at the same time.

The PCB subsystem uses queue operations and the `queued` field to prevent duplicate insertion.

A process is removed from its queue before becoming Running.

When a process yields, it is returned to the Ready queue as appropriate.

When a process exits, it is not placed back into a queue.

### 9.6 Context Switching Errors

Context switching depends on correct register values and stack addresses.

Possible implementation errors include:

- Incorrect saved register order.
- Invalid stack pointers.
- Incorrect initial instruction pointers.
- Restoring the wrong process context.
- Failing to preserve the original execution context.

These problems may cause incorrect execution or a crash.

The interrupt handler and dispatcher must use the same context structure layout.

### 9.7 Unsupported System Calls

The R3 dispatcher handles `IDLE` and `EXIT`.

Unsupported operation codes must not trigger a process switch and should return `-1`.

---

## 10. Testing and Verification

R3 was compiled and tested independently from R4 using the R3 source version.

### 10.1 Compilation and Startup

The project was built using:

```bash
make clean
make
```

MPX was started using:

```bash
./mpx.sh
```

The system displayed:

```text
Welcome to MPX R3 1.0. Type "help" for a list of commands.

MPX>
```

This confirmed successful startup of the standalone R3 system.

### 10.2 Process Loading

The following command was used:

```text
loadr3
```

Output:

```text
5 R3 process(es) loaded.
```

This confirmed that all five R3 processes could be loaded.

### 10.3 Dispatching Test

The dispatcher was started with:

```text
yield
```

The test produced:

```text
dispatched proc1
dispatched proc2
dispatched proc3
dispatched proc4
dispatched proc5
exiting proc1
dispatched proc2
dispatched proc3
dispatched proc4
dispatched proc5
exiting proc2
dispatched proc3
dispatched proc4
dispatched proc5
exiting proc3
dispatched proc4
dispatched proc5
exiting proc4
dispatched proc5
exiting proc5
```

This demonstrated that all five processes executed, yielded the CPU, resumed, and eventually terminated.

The output contained 15 dispatch messages, exceeding the requirement to demonstrate at least four dispatches.

### 10.4 Return to Command Handler

After the five processes terminated, the MPX command prompt returned.

Additional `yield` commands did not cause a crash or restart completed processes.

This demonstrated that the system could return to its original command handler context after process execution finished.

### 10.5 Suspended Processes

The R3 process loading system also provides a suspended loading option.

The command:

```text
loadr3 suspended
```

loads all five test processes as suspended.

The `resume all` command removes suspension so Ready processes can execute.

Suspension and resumption behavior was observed during integration testing in the R4 build.

### 10.6 Test Summary

The standalone R3 dispatcher successfully demonstrated:

- Loading all five test processes.
- More than four process dispatches.
- Cooperative multitasking.
- Process context preservation across execution.
- Process termination.
- Returning control to the command handler.

These tests provide evidence that the main R3 dispatching requirements are functioning.

---

## 11. Differences Between R2 and R3

R2 introduced process management, but processes did not execute code.

R3 extends that design by implementing execution contexts and a dispatcher.

| Feature | R2 | R3 |
|---|---|---|
| PCB allocation | Yes | Yes |
| Process queues | Yes | Yes |
| Process priorities | Yes | Yes |
| Suspend and resume | Yes | Yes |
| Arbitrary PCB creation command | Yes | Removed |
| Load executable test processes | No | Yes |
| CPU context structure | No | Yes |
| Assembly system call ISR | No | Yes |
| Process dispatching | No | Yes |
| Cooperative multitasking | No | Yes |
| `IDLE` process yielding | No | Yes |
| `EXIT` process termination | No | Yes |
| Saved execution context | No | Yes |

R3 provides the dispatching foundation used in R4, where the command handler and system idle process are also scheduled through the same mechanism.

## R3 Implementation Details (Source-Verified)

### Dispatcher Helpers

`next_ready()` obtains the first PCB from `pcb_ready_head()`.
It removes that PCB using `pcb_remove()` and returns it.
If there is no eligible PCB or removal fails, it returns `NULL`.

`dispatch(struct pcb *next)` sets the selected process state to
`RUNNING`, updates `current_process`, and returns its saved
`stack_pointer` as a `struct context *`.

### IDLE Behavior

`sys_call()` saves the current process's stack pointer, sets its
state to `READY`, and reinserts it into the queue when another
eligible process is available. It then dispatches the selected PCB.

If no eligible process exists, the current context continues.

### EXIT Behavior

When a running process exits, `sys_call()` calls `pcb_free()`,
clears `current_process`, and selects the next ready PCB.

Memory reclamation remains limited until R5, as documented
in the source code. If no ready PCB exists, the dispatcher
restores `original_context`.

### Assembly Interrupt Handler

`sys_call_isr.s` uses `pushad` and `popad` for general-purpose
register preservation and separately saves/restores the
segment registers. It calls `sys_call()`, loads the returned
context pointer into ESP, and returns using `iret`.

### Context Structure Location

The CPU context structure is defined in:
`include/mpx/pcb.h`
