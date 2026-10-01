# MPX User Manual

## 1. Introduction

This manual explains how to use the current MPX operating system command interface through Module R2.

MPX provides a serial-based command interface that allows users to:

- View the MPX version
- Read and change the system date and time
- Get command help
- Create and delete processes
- Block and unblock processes
- Suspend and resume processes
- Change process priorities
- Display process information
- Safely shut down the system

---

## 2. Starting MPX

Open a terminal in the MPX project directory and build the system:

```bash
make
```

After the build completes, start MPX with:

```bash
./mpx.sh
```

MPX initializes the system and displays the command interface.

Example:

```text
Welcome to MPX R2 1.0. Type "help" for a list of commands.

MPX>
```

When the `MPX>` prompt appears, MPX is ready to receive commands.

---

## 3. MPX Command Prompt

MPX uses a text-based command interface through the serial port.

Commands are entered at:

```text
MPX>
```

Press Enter to execute a command. MPX displays the result and then returns to the prompt.

Example:

```text
MPX> version
MPX version R2 1.0
Compiled Sep 30 2026 at 14:32:24

MPX>
```

Commands and process names are case-sensitive.

---

## 4. Process Concepts

MPX uses Process Control Blocks (PCBs) to store information about processes.

At the current stage of the project, processes can be created, managed, moved between states, and displayed.

### 4.1 Process Name

Every process has a unique name.

Process names:

- Can contain up to 8 characters
- Cannot contain spaces
- Must be unique

The process name is used with commands such as:

```text
block proc1
suspend proc1
show pcb proc1
```

### 4.2 Process Class

Every process has a class.

```text
0 = User
1 = System
```

User processes can be managed using all process commands.

System processes are protected. They cannot be:

- Deleted
- Blocked
- Suspended
- Assigned a new priority

### 4.3 Priority

Process priorities range from:

```text
0 to 9
```

A lower number means a higher priority.

```text
0 = Highest priority
9 = Lowest priority
```

Ready processes are kept in priority order.

Processes with the same priority remain in the order they entered that priority level.

### 4.4 Process State

A process can be:

```text
Ready
Blocked
```

Ready means the process is available to run.

Blocked means the process is waiting and cannot run until it is unblocked.

New processes begin in the Ready state.

### 4.5 Suspended Status

Suspension is separate from the process state.

A process can therefore be:

```text
Ready
Ready + Suspended
Blocked
Blocked + Suspended
```

Suspending a process does not change whether it is Ready or Blocked.

The suspended status is displayed as:

```text
Yes
No
```

---

## 5. Commands

The available MPX commands are:

```text
help [command]
version

create <name> <class> <priority>
delete <name>
block <name>
unblock <name>
suspend <name>
resume <name>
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

---

### 5.1 help

Displays information about MPX commands.

Usage:

```text
help
```

Example:

```text
MPX> help
```

To display information about a specific command:

```text
help <command>
```

Example:

```text
MPX> help create
create - Create a new PCB.
Usage: create <name> <class> <priority>
Class: 0 = User, 1 = System. Priority: 0-9.
```

If the command is not recognized:

```text
No help available: that is not a known command.
```

---

### 5.2 version

Displays the current MPX version and build information.

Usage:

```text
version
```

Example:

```text
MPX> version
MPX version R2 1.0
Compiled Sep 30 2026 at 14:32:24
```

The version is updated for each MPX module.

---

### 5.3 create

Creates a new process.

Usage:

```text
create <name> <class> <priority>
```

Parameters:

- `<name>` — Unique process name, up to 8 characters.
- `<class>` — `0` for User or `1` for System.
- `<priority>` — `0` through `9`.

Example:

```text
MPX> create proc1 0 3
PCB created successfully.
```

The new process starts Ready and not suspended.

Possible errors:

```text
Error: class must be 0 (User) or 1 (System).
Usage: create <name> <class> <priority>
Error: priority must be between 0 and 9.
Error: a process with that name already exists.
Error: could not create PCB.
```

---

### 5.4 delete

Deletes a user process.

Usage:

```text
delete <name>
```

Example:

```text
MPX> delete proc1
PCB deleted successfully.
```

A process can be deleted whether it is Ready, Blocked, or Suspended.

System processes cannot be deleted.

Possible errors:

```text
Usage: delete <name>
Error: process not found.
Error: system processes cannot be deleted.
Error: could not remove PCB from its queue.
```

---

### 5.5 block

Moves a user process into the Blocked state.

Usage:

```text
block <name>
```

Example:

```text
MPX> block proc1
PCB blocked successfully.
```

Blocking a process does not change its suspended status.

Possible errors:

```text
Error: process not found.
Error: system process cannot be blocked.
Error: process is already blocked.
Error: could not remove PCB from its queue.
```

---

### 5.6 unblock

Moves a Blocked process back to Ready.

Usage:

```text
unblock <name>
```

Example:

```text
MPX> unblock proc1
PCB unblocked successfully.
```

The process returns to the Ready queue according to its priority.

Its suspended status does not change.

Possible errors:

```text
Error: process not found.
Error: process is not blocked.
Error: could not remove PCB from its queue.
```

---

### 5.7 suspend

Suspends a user process.

Usage:

```text
suspend <name>
```

Example:

```text
MPX> suspend proc1
PCB suspended successfully.
```

The process remains in its current Ready or Blocked state.

System processes cannot be suspended.

Possible errors:

```text
Error: process not found.
Error: system processes cannot be suspended.
Error: process is already suspended.
Error: could not remove PCB from its queue.
```

---

### 5.8 resume

Resumes a suspended process.

Usage:

```text
resume <name>
```

Example:

```text
MPX> resume proc1
PCB resumed successfully.
```

The process remains in its current Ready or Blocked state.

Possible errors:

```text
Error: process not found.
Error: process is not suspended.
Error: could not remove PCB from its queue.
```

---

### 5.9 set priority

Changes the priority of a user process.

Usage:

```text
set priority <name> <priority>
```

Example:

```text
MPX> set priority proc1 0
PCB priority changed successfully.
```

Priority must be between `0` and `9`.

If the process is Ready, it is moved to the correct position in the Ready queue.

System process priorities cannot be changed.

Possible errors:

```text
Usage: set priority <name> <priority>
Error: priority must be between 0 and 9.
Error: process not found.
Error: system process priority cannot be changed.
Error: could not remove PCB from its queue.
```

---

### 5.10 show pcb

Displays information about one process.

Usage:

```text
show pcb <name>
```

Example:

```text
MPX> show pcb proc1

Name: proc1
Class: User
State: Ready
Suspended: No
Priority: 3
```

If the process cannot be found:

```text
Error: process not found.
```

---

### 5.11 show ready

Displays all Ready processes.

Usage:

```text
show ready
```

Example:

```text
MPX> show ready

Name: sys1
Class: System
State: Ready
Suspended: No
Priority: 0

Name: proc1
Class: User
State: Ready
Suspended: No
Priority: 3
```

Non-suspended Ready processes are displayed first in priority order, followed by suspended Ready processes.

---

### 5.12 show blocked

Displays all Blocked processes.

Usage:

```text
show blocked
```

Example:

```text
MPX> show blocked

Name: proc1
Class: User
State: Blocked
Suspended: No
Priority: 3
```

Non-suspended Blocked processes are displayed first, followed by suspended Blocked processes.

---

### 5.13 show all

Displays every process currently stored in the process queues.

Usage:

```text
show all
```

Processes are displayed in this order:

1. Ready and not suspended
2. Blocked and not suspended
3. Ready and suspended
4. Blocked and suspended

If there are no processes, nothing is displayed.

---

### 5.14 get time

Displays the current system time.

Usage:

```text
get time
```

Example:

```text
MPX> get time
The current time is 18:38:38
```

The system uses a 24-hour clock:

```text
hh:mm:ss
```

---

### 5.15 set time

Changes the current system time.

Usage:

```text
set time hh:mm:ss
```

Valid ranges:

```text
Hours:   0-23
Minutes: 0-59
Seconds: 0-59
```

Example:

```text
MPX> set time 18:35:00
The current time is 18:35:00
```

Invalid times produce an error and do not change the RTC.

---

### 5.16 get date

Displays the current system date.

Usage:

```text
get date
```

Example:

```text
MPX> get date
The current date is 09/30/2026
```

The date is displayed as:

```text
mm/dd/yyyy
```

---

### 5.17 set date

Changes the current system date.

Usage:

```text
set date mm/dd/yy
```

The month must be between `1` and `12`.

The day must exist in the selected month.

The year must be entered as two digits between `00` and `99`.

Example:

```text
MPX> set date 09/30/26
The current date is 09/30/2026
```

MPX also handles leap years when validating February dates.

---

### 5.18 shutdown

Shuts down MPX.

Usage:

```text
shutdown
```

MPX requires confirmation.

Example:

```text
MPX> shutdown
Shut down MPX? Type "yes" to confirm: yes
klogv: Starting system shutdown procedure...
klogv: Halting CPU...
```

To cancel:

```text
MPX> shutdown
Shut down MPX? Type "yes" to confirm: no
Shutdown cancelled.
```

Entering anything other than `yes` or `y` cancels the shutdown.

---

## 6. Keyboard Input

MPX receives input through the serial port.

Supported input includes:

- Letters `A-Z` and `a-z`
- Numbers `0-9`
- Space
- Backspace
- Delete
- Left arrow
- Right arrow
- Up arrow
- Down arrow
- Enter

Backspace and Delete remove characters while entering a command.

The left and right arrows move the cursor through the current command.

The up and down arrows are recognized but do not provide command history.

MPX echoes characters back to the terminal while the user types.

---

## 7. Error Messages

MPX displays error messages when commands or arguments are invalid.

### Unknown Command

```text
Unrecognized command. Type "help" for a list.
```

### Process Not Found

```text
Error: process not found.
```

Process names must match exactly.

### Invalid Class

```text
Error: class must be 0 (User) or 1 (System).
```

### Invalid Priority

```text
Error: priority must be between 0 and 9.
```

### Duplicate Process Name

```text
Error: a process with that name already exists.
```

### Process Creation Failure

```text
Error: could not create PCB.
```

### Protected System Process

Depending on the command:

```text
Error: system processes cannot be deleted.
Error: system process cannot be blocked.
Error: system processes cannot be suspended.
Error: system process priority cannot be changed.
```

### Invalid Process State

```text
Error: process is already blocked.
Error: process is not blocked.
Error: process is already suspended.
Error: process is not suspended.
```

### Queue Error

```text
Error: could not remove PCB from its queue.
```

This indicates an internal PCB queue problem and should not normally occur.

### Invalid Time

Example:

```text
Error: hours must be between 0 and 23.
```

### Invalid Date

Example:

```text
Error: that day does not exist in the month given.
```

### Incorrect Command Format

MPX displays the expected usage when required arguments are missing or invalid.

Examples:

```text
Usage: create <name> <class> <priority>
Usage: delete <name>
Usage: set priority <name> <priority>
Usage: set time hh:mm:ss   (24 hour clock)
```

Use `help` or `help <command>` to check command syntax.

---

## 8. Example Session

The following example demonstrates several MPX features:

```text
Welcome to MPX R2 1.0. Type "help" for a list of commands.

MPX> create proc1 0 3
PCB created successfully.

MPX> create proc2 0 1
PCB created successfully.

MPX> create sys1 1 0
PCB created successfully.

MPX> show ready

Name: sys1
Class: System
State: Ready
Suspended: No
Priority: 0

Name: proc2
Class: User
State: Ready
Suspended: No
Priority: 1

Name: proc1
Class: User
State: Ready
Suspended: No
Priority: 3

MPX> block proc1
PCB blocked successfully.

MPX> show pcb proc1

Name: proc1
Class: User
State: Blocked
Suspended: No
Priority: 3

MPX> unblock proc1
PCB unblocked successfully.

MPX> suspend proc2
PCB suspended successfully.

MPX> show pcb proc2

Name: proc2
Class: User
State: Ready
Suspended: Yes
Priority: 1

MPX> resume proc2
PCB resumed successfully.

MPX> set priority proc1 0
PCB priority changed successfully.

MPX> show all

Name: sys1
Class: System
State: Ready
Suspended: No
Priority: 0

Name: proc1
Class: User
State: Ready
Suspended: No
Priority: 0

Name: proc2
Class: User
State: Ready
Suspended: No
Priority: 1

MPX> delete sys1
Error: system processes cannot be deleted.

MPX> delete proc1
PCB deleted successfully.

MPX> show pcb proc1
Error: process not found.

MPX> shutdown
Shut down MPX? Type "yes" to confirm: yes
klogv: Starting system shutdown procedure...
klogv: Halting CPU...
```

When two Ready processes have the same priority, they remain in FIFO order within that priority. For example, after `proc1` is changed to priority `0`, it appears after `sys1`, which was already at priority `0`.

The session ends after the shutdown command is confirmed.