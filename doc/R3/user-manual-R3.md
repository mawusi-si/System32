# MPX R3 User Manual

## 1. Introduction

This manual explains how to use the MPX command interface. It's for anyone who hasn't used MPX before and covers the commands needed to work with the system.

R3 adds process execution and dispatching on top of the R1 and R2 features. R1 introduced the command interface, version, date and time commands, and shutdown. R2 added Process Control Blocks (PCBs), process management, and process queues.

In R3, processes can actually execute, give up the CPU, resume execution, and terminate. The system uses cooperative multitasking, meaning processes voluntarily give up the CPU instead of being interrupted by a timer.

R3 also adds commands to load test processes, execute them using the dispatcher, and manage suspended processes.

## 2. Starting MPX

Open a terminal in the MPX project folder and build it:

```
make
```

Then start MPX with:

```
./mpx.sh
```

Once MPX is ready, it prints a welcome message and the `MPX>` prompt.

Example:

```
Welcome to MPX R3 1.0. Type "help" for a list of commands.

MPX>
```

When you see `MPX>`, you can type a command.

## 3. MPX Command Prompt

MPX uses a text command interface over the serial port. You type commands at the `MPX>` prompt.

Press Enter to run a command. MPX prints the result and then shows the prompt again.

For example:

```
MPX> loadr3
5 R3 process(es) loaded.

MPX>
```

Unlike R2, R3 can execute processes instead of only managing their PCBs.

Loading processes places them in the Ready queue. To begin execution, use the `yield` command.

For example:

```
MPX> yield
dispatched proc1
dispatched proc2
dispatched proc3
```

The dispatcher continues selecting processes until they finish or there are no eligible processes left to execute.

## 4. Process Concepts

R3 uses Process Control Blocks (PCBs) to store information about processes. Each PCB contains information needed to manage the process and save its execution context.

R2 introduced PCBs and process queues, but processes did not execute any code. R3 adds context switching, which allows the CPU to execute multiple processes.

### 4.1 Process Name

Every process has a unique name.

R3 includes five test processes:

```
proc1
proc2
proc3
proc4
proc5
```

Each process is associated with a function that executes when the dispatcher selects it.

### 4.2 Process Class

Each process belongs to one of two classes:

- `User` — A process that can be managed using the process commands.
- `System` — A protected process that cannot be deleted, blocked, suspended, or assigned a new priority through normal commands.

The five R3 test processes belong to the User class.

### 4.3 Priority

Process priorities range from `0` to `9`.

- `0` — Highest priority.
- `9` — Lowest priority.

Ready processes are organized by priority. Processes with the same priority remain in the order they entered that priority level.

The R3 test processes are loaded with priority `1` in the tested version.

### 4.4 Process State

A process can be in one of the following states:

- `Ready` — The process is available for execution.
- `Running` — The process is currently executing on the CPU.
- `Blocked` — The process cannot execute until it is unblocked.

When a running process calls `sys_req(IDLE)`, it voluntarily gives up the CPU and may return to the Ready queue.

When a process calls `sys_req(EXIT)`, it terminates and its PCB is removed.

### 4.5 Suspended Status

Suspension is separate from the process state.

A process can be:

- Ready and not suspended.
- Ready and suspended.
- Blocked and not suspended.
- Blocked and suspended.

A suspended process cannot execute until it is resumed.

### 4.6 Context Switching

Context switching allows the system to stop executing one process and start executing another.

The execution context includes CPU register values, the instruction pointer, stack pointer, and other information needed to continue execution.

When a process gives up the CPU, MPX saves its context and selects another ready, non-suspended process.

This allows processes to continue execution from where they previously stopped.

### 4.7 Cooperative Multitasking

R3 uses cooperative multitasking.

A process gives up the CPU by calling:

```
sys_req(IDLE)
```

A process finishes execution by calling:

```
sys_req(EXIT)
```

The dispatcher selects another process when the current process yields or exits.

## 5. Commands

### 5.1 help

`help` displays information about MPX commands.

Usage:

```
help
```

You can also request information about a specific command.

Usage:

```
help <command>
```

Example:

```
MPX> help loadr3
```

The main R3 commands include:

```
help [command]
version
loadr3 [suspended]
load <name>
yield
delete <name>
block <name>
unblock <name>
suspend <name>
resume <name>
resume all
set priority <name> <priority>
show pcb <name>
show ready
show blocked
show all
get time
set time hh:mm:ss
get date
set date mm/dd/yy
shutdown
```

The R2 `create` command has been removed because R3 requires processes to have an execution context.

### 5.2 version

`version` shows the current MPX version and compilation information.

Usage:

```
version
```

Example:

```
MPX> version
MPX version R3 1.0
```

The compilation information depends on when the kernel was built.

### 5.3 loadr3

`loadr3` loads all five R3 test processes into the Ready queue.

Usage:

```
loadr3
```

Example:

```
MPX> loadr3
5 R3 process(es) loaded.
```

The five processes are:

```
proc1
proc2
proc3
proc4
proc5
```

They are created as User processes with priority `1`, in the Ready state, and not suspended.

The processes do not begin executing until the command handler yields the CPU.

### 5.4 loadr3 suspended

`loadr3 suspended` loads all five R3 processes in a suspended state.

Usage:

```
loadr3 suspended
```

Example:

```
MPX> loadr3 suspended
5 R3 process(es) loaded as suspended.
```

The processes are Ready but suspended.

Even if the command handler yields the CPU, the suspended processes cannot execute.

Use `resume all` to allow them to run.

### 5.5 load

`load` loads one R3 test process instead of all five.

Usage:

```
load <name>
```

Valid process names are:

```
proc1
proc2
proc3
proc4
proc5
```

Example:

```
MPX> load proc1
proc1 loaded.
```

The process is placed in the Ready queue and can execute when the dispatcher selects it.

### 5.6 yield

`yield` gives the CPU to the dispatcher so ready processes can execute.

Usage:

```
yield
```

Example:

```
MPX> loadr3
5 R3 process(es) loaded.

MPX> yield
dispatched proc1
dispatched proc2
dispatched proc3
dispatched proc4
dispatched proc5
```

Each process executes and may voluntarily give up the CPU.

The dispatcher saves the current process context and switches to another eligible process.

Processes eventually terminate by issuing `sys_req(EXIT)`.

If there are no eligible processes, `yield` returns control to the command handler without executing another process.

### 5.7 resume all

`resume all` removes the suspended status from all suspended processes.

Usage:

```
resume all
```

Example:

```
MPX> loadr3 suspended
5 R3 process(es) loaded as suspended.

MPX> resume all
5 PCB(s) resumed.
```

The processes become eligible for execution if they are in the Ready state.

Blocked processes must also be unblocked before they can execute.

### 5.8 delete

`delete` removes a User process from MPX.

Usage:

```
delete <name>
```

Example:

```
MPX> delete proc1
PCB deleted successfully.
```

A System process cannot be deleted.

A process that has already exited will no longer exist in the process queues.

### 5.9 block

`block` changes a User process from Ready to Blocked.

Usage:

```
block <name>
```

Example:

```
MPX> block proc1
PCB blocked successfully.
```

A blocked process cannot execute until it is unblocked.

Blocking does not change the suspended status.

### 5.10 unblock

`unblock` changes a Blocked process back to Ready.

Usage:

```
unblock <name>
```

Example:

```
MPX> unblock proc1
PCB unblocked successfully.
```

If the process is not suspended, it becomes eligible for execution.

### 5.11 suspend

`suspend` prevents a process from being dispatched.

Usage:

```
suspend <name>
```

Example:

```
MPX> suspend proc1
PCB suspended successfully.
```

Suspending a process does not change whether it is Ready or Blocked.

System processes cannot be suspended through this command.

### 5.12 resume

`resume` removes the suspended status from one process.

Usage:

```
resume <name>
```

Example:

```
MPX> resume proc1
PCB resumed successfully.
```

If the process is Ready, it becomes eligible for execution.

### 5.13 set priority

`set priority` changes a User process's priority.

Usage:

```
set priority <name> <priority>
```

Example:

```
MPX> set priority proc1 5
PCB priority changed successfully.
```

Priorities must be between `0` and `9`.

A lower number represents a higher priority.

### 5.14 show pcb

`show pcb` displays the information stored in one process's PCB.

Usage:

```
show pcb <name>
```

Example:

```
MPX> show pcb proc1
Name: proc1
Class: User
State: Ready
Suspended: Yes
Priority: 1
```

The displayed information includes the process name, class, state, suspended status, and priority.

### 5.15 show ready

`show ready` displays the processes in the Ready queue.

Usage:

```
show ready
```

Example:

```
MPX> show ready
Name: proc1
Class: User
State: Ready
Suspended: No
Priority: 1
```

Only processes that are Ready and not suspended can be selected for execution.

### 5.16 show blocked

`show blocked` displays processes in the Blocked queue.

Usage:

```
show blocked
```

Blocked processes cannot execute until they are unblocked.

### 5.17 show all

`show all` displays all existing processes and their information.

Usage:

```
show all
```

Example:

```
MPX> show all
Name: proc1
Class: User
State: Ready
Suspended: No
Priority: 1
```

When a process exits, it is removed from the system and no longer appears in the output.

### 5.18 get time

`get time` displays the current time from the real-time clock.

Usage:

```
get time
```

Example:

```
MPX> get time
The current time is 18:38:38
```

Time is displayed using the 24-hour format:

```
hh:mm:ss
```

### 5.19 set time

`set time` changes the system time.

Usage:

```
set time hh:mm:ss
```

Example:

```
MPX> set time 18:35:00
The current time is 18:35:00
```

Hours must be between 0 and 23. Minutes and seconds must be between 0 and 59.

### 5.20 get date

`get date` displays the current date.

Usage:

```
get date
```

Example:

```
MPX> get date
The current date is 09/30/2026
```

### 5.21 set date

`set date` changes the system date.

Usage:

```
set date mm/dd/yy
```

Example:

```
MPX> set date 09/30/26
The current date is 09/30/2026
```

The date must contain a valid month, day, and year.

### 5.22 shutdown

`shutdown` exits the command handler and shuts down MPX.

Usage:

```
shutdown
```

MPX asks for confirmation before shutting down.

Example:

```
MPX> shutdown
Shut down MPX? Type "yes" to confirm: yes

klogv: Starting system shutdown procedure...
klogv: Halting CPU...
```

Entering `no` cancels the shutdown.

## 6. Keyboard Input

MPX receives keyboard input through the serial port.

It supports regular letters, numbers, spaces, and several special keys.

Supported input includes:

- Letters `A-Z` and `a-z`.
- Numbers `0-9`.
- Space.
- Backspace.
- Delete.
- Left and right arrow keys.
- Up and down arrow keys.
- Enter.

Backspace and Delete can remove characters while typing.

The left and right arrow keys allow movement within the current input line.

Up and down arrows are recognized, but the command interface does not provide command history.

## 7. Error Messages

MPX displays error messages when a command is invalid or a requested operation cannot be completed.

### 7.1 Unknown Command

If a command is not recognized:

```
Unrecognized command. Type "help" for a list.
```

Use `help` to display the available commands.

### 7.2 Process Not Found

If a process does not exist:

```
Error: process not found.
```

This can happen when a process has already terminated or an incorrect name is entered.

### 7.3 Duplicate Process

A process cannot be loaded twice using the same name while its PCB still exists.

MPX reports a loading error if the name is already in use.

### 7.4 Invalid Priority

Priorities must be between `0` and `9`.

An invalid priority produces an error.

### 7.5 Protected System Process

Certain operations cannot be performed on System processes.

Possible errors include:

```
Error: system processes cannot be deleted.
Error: system process cannot be blocked.
Error: system processes cannot be suspended.
Error: system process priority cannot be changed.
```

### 7.6 Invalid Process State

Trying to block an already blocked process or resume a process that is not suspended produces an error.

Examples:

```
Error: process is already blocked.
Error: process is not blocked.
Error: process is already suspended.
Error: process is not suspended.
```

### 7.7 No Eligible Processes

If the Ready queue is empty or contains only suspended processes, `yield` does not dispatch another process.

The command handler continues running.

This is expected behavior, not an error.

## 8. Example Session

The following example demonstrates loading, executing, and terminating the five R3 test processes.

This output is from the standalone R3 dispatching test.

```
Welcome to MPX R3 1.0. Type "help" for a list of commands.

MPX> loadr3
5 R3 process(es) loaded.

MPX> yield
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

MPX> yield

MPX> yield

MPX> yield
```

The example demonstrates cooperative multitasking.

All five processes execute, give up the CPU, resume execution, and eventually terminate.

After the processes exit, the Ready queue no longer contains those test processes.

Additional `yield` commands return to the command handler because there are no eligible processes left to execute.

## 9. Differences Between R2 and R3

R3 builds on the process management features introduced in R2.

The main difference is that R3 supports actual process execution.

| Feature | R2 | R3 |
|---|---|---|
| Command interface | Yes | Yes |
| PCB management | Yes | Yes |
| Ready and Blocked queues | Yes | Yes |
| Process suspension | Yes | Yes |
| Process priorities | Yes | Yes |
| Create arbitrary PCB | Yes | Removed |
| Load test processes | No | Yes |
| Execute processes | No | Yes |
| Context switching | No | Yes |
| Cooperative multitasking | No | Yes |
| Yield CPU | No | Yes |
| Process termination through `EXIT` | No | Yes |

R3 introduces the foundation needed for R4, where the command handler and idle process also become scheduled processes.

