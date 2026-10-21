# MPX R2 User Manual

## 1. Introduction

This manual explains how to use the MPX command interface. It's for anyone who hasn't used MPX before and covers the commands you need to work with the system.

R2 adds Process Control Blocks (PCBs) and process management on top of the R1 commands. R1 already let you check the version, get and set the date and time, get help, and shut down. R2 also lets you create and delete processes, block and unblock them, suspend and resume them, change their priority, and show info about one process or a group of them.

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
Welcome to MPX R2 1.0. Type "help" for a list of commands.

MPX>
```

When you see `MPX>`, you can type a command.

## 3. MPX Command Prompt

MPX uses a text command interface over the serial port. You type commands at the `MPX>` prompt.

Press **Enter** to run a command. MPX prints the result and then shows `MPX>` again.

For example:

```
MPX> version
MPX version R2 1.0
Compiled Sep 30 2026 at 14:32:24

MPX>
```

Commands have to be typed using the names and formats in this manual. Command names and process names are case-sensitive.

## 4. Process Concepts

R2 adds processes. Each process is stored in MPX as a Process Control Block (PCB), which holds the info MPX needs to track it. In R2, processes are just records you can create, move between states, and display. They don't run any code yet.

Each PCB has these properties.

### 4.1 Name

Every process has a unique name. You use the name to refer to the process in all the process commands.

* A name can be at most **8 characters** long.
* A name can't have spaces.
* Two processes can't have the same name.

### 4.2 Class

The class says what kind of process it is.

* `0` — User process. You can use every R2 command on user processes.
* `1` — System process. System processes are protected. You can't delete, block, or suspend them, or change their priority.

The class shows up as `User` or `System`.

### 4.3 Priority

Priority is a number from `0` to `9`. A **lower number means higher priority**, so `0` is the highest and `9` is the lowest.

Ready processes are kept in priority order. If two processes have the same priority, they stay in the order they arrived. So a process that gets created, unblocked, resumed, or given a new priority goes after any ready processes that already have that priority.

### 4.4 State

The state says whether a process can run.

* `Ready` — The process can run. New processes start out ready.
* `Blocked` — The process is waiting and can't run until it's unblocked. Blocked processes are kept in the order they were blocked (first in, first out).

### 4.5 Suspended Status

A process can also be suspended, separate from its state. A suspended process is set aside and won't be picked to run until it's resumed. Suspending doesn't change the state, so a process can be ready and suspended, or blocked and suspended, at the same time.

The suspended status shows up as `Yes` or `No`.

## 5. Commands

### 5.1 help

`help` shows info about the MPX commands.

Usage:

```
help
```

Example:

```
MPX> help
```

You can also give it a command name to get more info about that command.

Usage:

```
help <command>
```

Example:

```
MPX> help create
create - Create a new PCB.
Usage: create <name> <class> <priority>
Class: 0 = User, 1 = System. Priority: 0-9.
```

This shows what `create` does and how to use it.

The commands are:

```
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

If you give `help` something that isn't a command, MPX prints:

```
No help available: that is not a known command.
```

### 5.2 version

`version` shows the MPX version and when the system was compiled.

Usage:

```
version
```

Example:

```
MPX> version
MPX version R2 1.0
Compiled Sep 30 2026 at 14:32:24
```

The version gets updated for each module.

### 5.3 create

`create` makes a new process and puts it in the ready state.

Usage:

```
create <name> <class> <priority>
```

Parameters:

* `<name>` — Unique process name, up to 8 characters, no spaces.
* `<class>` — `0` for a User process or `1` for a System process.
* `<priority>` — A number from `0` (highest) to `9` (lowest).

Example:

```
MPX> create proc1 0 3
PCB created successfully.
```

The new process starts out `Ready` and not suspended.

Possible errors:

```
Error: class must be 0 (User) or 1 (System).
Usage: create <name> <class> <priority>
Error: priority must be between 0 and 9.
Error: a process with that name already exists.
Error: could not create PCB.
```

You also get the class error if the name or class is missing, or (usually) if the name is longer than 8 characters, since MPX then sees something other than `0` or `1` where the class should be. You get the usage message if the priority is missing, isn't a whole number, or has extra text after it.

### 5.4 delete

`delete` removes a user process.

Usage:

```
delete <name>
```

Parameters:

* `<name>` — Name of the process to delete.

Example:

```
MPX> delete proc1
PCB deleted successfully.
```

You can delete a process whether it's ready, blocked, or suspended. You can't delete system processes.

Possible errors:

```
Usage: delete <name>
Error: process not found.
Error: system processes cannot be deleted.
Error: could not remove PCB from its queue.
```

### 5.5 block

`block` moves a user process to the blocked state.

Usage:

```
block <name>
```

Parameters:

* `<name>` — Name of the process to block.

Example:

```
MPX> block proc1
PCB blocked successfully.
```

Blocking doesn't change whether the process is suspended. If you block a suspended ready process, it becomes a suspended blocked process.

Possible errors:

```
Error: process not found.
Error: system process cannot be blocked.
Error: process is already blocked.
Error: could not remove PCB from its queue.
```

### 5.6 unblock

`unblock` moves a blocked process back to ready.

Usage:

```
unblock <name>
```

Parameters:

* `<name>` — Name of the process to unblock.

Example:

```
MPX> unblock proc1
PCB unblocked successfully.
```

The process goes back with the ready processes based on its priority. Unblocking doesn't change whether it's suspended.

Possible errors:

```
Error: process not found.
Error: process is not blocked.
Error: could not remove PCB from its queue.
```

### 5.7 suspend

`suspend` suspends a user process.

Usage:

```
suspend <name>
```

Parameters:

* `<name>` — Name of the process to suspend.

Example:

```
MPX> suspend proc1
PCB suspended successfully.
```

The process stays in whatever state it was in (`Ready` or `Blocked`). You can't suspend system processes.

Possible errors:

```
Error: process not found.
Error: system processes cannot be suspended.
Error: process is already suspended.
Error: could not remove PCB from its queue.
```

### 5.8 resume

`resume` resumes a suspended process.

Usage:

```
resume <name>
```

Parameters:

* `<name>` — Name of the process to resume.

Example:

```
MPX> resume proc1
PCB resumed successfully.
```

The process stays in its current state (`Ready` or `Blocked`) and just isn't suspended anymore.

Possible errors:

```
Error: process not found.
Error: process is not suspended.
Error: could not remove PCB from its queue.
```

### 5.9 set priority

`set priority` changes a user process's priority.

Usage:

```
set priority <name> <priority>
```

Parameters:

* `<name>` — Name of the process to change.
* `<priority>` — New priority, from `0` (highest) to `9` (lowest).

Example:

```
MPX> set priority proc1 0
PCB priority changed successfully.
```

If the process is ready, it moves to its new spot in priority order, after any ready processes that already have that priority. You can't change a system process's priority.

Possible errors:

```
Usage: set priority <name> <priority>
Error: priority must be between 0 and 9.
Error: process not found.
Error: system process priority cannot be changed.
Error: could not remove PCB from its queue.
```

MPX checks the priority before it looks up the process, so a bad priority gets reported even if the name doesn't exist.

### 5.10 show pcb

`show pcb` shows the info for one process.

Usage:

```
show pcb <name>
```

Parameters:

* `<name>` — Name of the process to show.

Example:

```
MPX> show pcb proc1
Name: proc1
Class: User
State: Ready
Suspended: No
Priority: 3
```

Possible errors:

```
Error: process not found.
```

### 5.11 show ready

`show ready` shows every process in the ready state.

Usage:

```
show ready
```

Example:

```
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

Ready processes that aren't suspended come first, in priority order, then ready processes that are suspended. If there aren't any ready processes, nothing is printed.

### 5.12 show blocked

`show blocked` shows every process in the blocked state.

Usage:

```
show blocked
```

Example:

```
MPX> show blocked
Name: proc2
Class: User
State: Blocked
Suspended: No
Priority: 1
```

Blocked processes that aren't suspended come first, in the order they were blocked, then blocked processes that are suspended. If there aren't any blocked processes, nothing is printed.

### 5.13 show all

`show all` shows every process in the system.

Usage:

```
show all
```

Processes are shown in this order:

1. Ready processes that are not suspended
2. Blocked processes that are not suspended
3. Ready processes that are suspended
4. Blocked processes that are suspended

If there aren't any processes, nothing is printed.

### 5.14 get time

`get time` shows the current time from the real-time clock.

Usage:

```
get time
```

Example:

```
MPX> get time
The current time is 18:38:38
```

The time uses a 24-hour clock in this format:

```
hh:mm:ss
```

### 5.15 set time

`set time` changes the system time.

Usage:

```
set time hh:mm:ss
```

It's a 24-hour clock. Hours have to be 0 to 23. Minutes and seconds have to be 0 to 59.

Example:

```
MPX> set time 18:35:00
The current time is 18:35:00
```

If the time is invalid, MPX prints an error and doesn't change the time.

### 5.16 get date

`get date` shows the current date from the real-time clock.

Usage:

```
get date
```

Example:

```
MPX> get date
The current date is 09/30/2026
```

The date is shown in this format:

```
mm/dd/yyyy
```

### 5.17 set date

`set date` changes the system date.

Usage:

```
set date mm/dd/yy
```

The month has to be 1 to 12. The day has to be valid for that month. The year is two digits, 00 to 99.

Example:

```
MPX> set date 09/30/26
The current date is 09/30/2026
```

MPX checks that the day actually exists in that month, and it handles leap years for February.

### 5.18 shutdown

`shutdown` exits the command handler so the system can halt.

Usage:

```
shutdown
```

MPX asks you to confirm first.

Example:

```
MPX> shutdown
Shut down MPX? Type "yes" to confirm: yes
klogv: Starting system shutdown procedure...
klogv: Halting CPU...
```

To cancel, type anything other than `yes` or `y`.

Example:

```
MPX> shutdown
Shut down MPX? Type "yes" to confirm: no
Shutdown cancelled.
```

## 6. Keyboard Input

MPX gets input through the serial port, not a normal keyboard device.

It supports regular letters and numbers, spaces, and some special keys.

Supported input:

* Letters `A-Z` and `a-z`
* Numbers `0-9`
* Space
* Backspace
* Delete
* Left arrow
* Right arrow
* Up arrow
* Down arrow
* Carriage return
* Newline

Backspace and Delete remove characters while you type. The left and right arrows move the cursor in the current line.

The up and down arrows are recognized but there's no command history.

Serial input doesn't echo characters on its own, so MPX echoes them back as you type.

## 7. Error Messages

MPX prints a message when it doesn't recognize a command or when you enter something invalid.

### Unknown command

If you type a command MPX doesn't know, it prints:

```
Unrecognized command. Type "help" for a list.
```

You can type `help` to see the commands.

### Process not found

If a process command uses a name that doesn't exist, MPX prints:

```
Error: process not found.
```

You can get this from `delete`, `block`, `unblock`, `suspend`, `resume`, `set priority`, and `show pcb`. You also get it from `block`, `unblock`, `suspend`, `resume`, and `show pcb` if you don't give a name. Names have to match exactly, so extra spaces after the name also cause this.

### Invalid class

If the class for `create` isn't `0` or `1`, MPX prints:

```
Error: class must be 0 (User) or 1 (System).
```

### Invalid priority

If the priority for `create` or `set priority` isn't between `0` and `9`, MPX prints:

```
Error: priority must be between 0 and 9.
```

### Duplicate name

If you `create` a process with a name that's already used, MPX prints:

```
Error: a process with that name already exists.
```

### Process could not be created

If MPX can't create the PCB, like if memory couldn't be allocated, it prints:

```
Error: could not create PCB.
```

### Protected system process

Some commands can't be used on system processes. MPX prints one of these:

```
Error: system processes cannot be deleted.
Error: system process cannot be blocked.
Error: system processes cannot be suspended.
Error: system process priority cannot be changed.
```

### Invalid state change

If a process is already in the state you asked for, or isn't in the state the command needs, MPX prints one of these:

```
Error: process is already blocked.
Error: process is not blocked.
Error: process is already suspended.
Error: process is not suspended.
```

### Internal queue error

If MPX can't take a process out of its current list while changing it, it prints:

```
Error: could not remove PCB from its queue.
```

This means something went wrong internally. You shouldn't see it in normal use.

### Invalid time

If the time is invalid, MPX prints an error with the valid range.

For example:

```
Error: hours must be between 0 and 23.
```

### Invalid date

If the date is invalid, MPX prints an error.

For example:

```
Error: that day does not exist in the month given.
```

### Incorrect command format

If a command is missing info it needs, MPX prints the correct usage.

For example:

```
Usage: create <name> <class> <priority>
Usage: delete <name>
Usage: set priority <name> <priority>
Usage: set time hh:mm:ss   (24 hour clock)
```

You can also use `help` to check the format for a command.

## 8. Example Session

Here's an example of a normal MPX R2 session:

```
Welcome to MPX R2 1.0. Type "help" for a list of commands.

MPX> version
MPX version R2 1.0
Compiled Sep 30 2026 at 14:32:24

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

MPX> show blocked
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

After `set priority proc1 0`, `proc1` shows up after `sys1` because they both have priority `0` and `sys1` was already in the ready list.

The session ends once shutdown is confirmed.
