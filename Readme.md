# System32 - MPX Operating System

System32 is our implementation of the MPX operating system developed for CS 450 Operating Systems Structure at West Virginia University.

The project is developed incrementally throughout the semester. Each release adds new operating system functionality, including command handling, process control, scheduling, memory management, and I/O.

## Project Goals

The goal of MPX is to build and understand the major components of an operating system by implementing them directly in C and x86 assembly.

Throughout the project, we work with concepts including:

- Kernel initialization
- Serial I/O
- System calls and interrupts
- Process Control Blocks (PCBs)
- Process queues and priorities
- Process scheduling and context switching
- Cooperative multitasking
- Memory management
- Device I/O

## Project Progress

| Release | Focus | Status |
|---|---|---|
| R0 | Kernel setup and development environment | Complete |
| R1 | Command handler and serial I/O | Complete |
| R2 | Process Control Blocks and process queues | Complete |
| R3 | Process loading, dispatching, and context switching | Complete |
| R4 | System processes, cooperative scheduling, and alarms | Complete |
| R5 | Memory management | Upcoming |
| R6 | I/O and final system integration | Upcoming |

## Current Features

The system currently supports:

- Serial terminal input and output
- Interactive command handler running as a system process
- System version information
- Real-Time Clock date and time commands
- System shutdown with confirmation
- PCB creation and management
- Ready, Blocked, Suspended Ready, and Suspended Blocked queues
- Process priorities and scheduling
- Process suspension and resumption
- Process blocking and unblocking
- Process information and queue displays
- User and system process classes
- Process loading and context switching
- Cooperative multitasking using `IDLE` and `EXIT` system requests
- Five R3 test processes (`proc1` through `proc5`)
- Dedicated lowest-priority idle process
- Multiple independent alarms with custom messages
- Command validation and error handling

## MPX Commands

### General Commands

```text
help
help <command>
version
get time
set time hh:mm:ss
get date
set date mm/dd/yy
shutdown
```

### Process Management Commands

```text
load <name>
loadr3
loadr3 suspended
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
```

The `loadr3` command loads five test processes that demonstrate cooperative multitasking and context switching.

The `loadr3 suspended` command loads the processes into the Suspended Ready queue. Use `resume all` to make them eligible for execution.

Priority values range from `0` to `9`, where `0` is the highest priority and `9` is the lowest.

### Alarm Commands

```text
alarm hh:mm:ss <message>
```

Example:

```text
alarm 18:30:00 Complete the assignment
```

Each alarm runs as an independent user process. The system checks the Real-Time Clock and displays the message when the requested time is reached.

Multiple alarms can run independently, and messages may contain spaces.

Times use the 24-hour clock. Alarms set for times that have already passed will trigger when their processes execute rather than waiting until the next day.

## Building MPX

From the root of the repository:

```bash
make clean
make
```

This produces:

```text
kernel.bin
```

## Running MPX

Run the system using QEMU:

```bash
./mpx.sh
```

After booting, MPX initializes the kernel, creates the command handler and idle processes, and starts the dispatcher.

The interactive command prompt appears:

```text
Welcome to MPX R4 1.0. Type "help" for a list of commands.
IDLE PROCESS EXECUTING.

MPX>
```

Use:

```text
help
```

to display the available commands.

For information about a specific command:

```text
help <command>
```

Example:

```text
help alarm
```

To shut down MPX:

```text
shutdown
```

Type `yes` to confirm. The system exits the command handler and completes the shutdown procedure.

## Project Structure

```text
System32/
├── include/        Header files and interfaces
├── kernel/         Kernel initialization, PCB management, dispatcher
├── lib/            Shared library functions
├── user/           Command handler, alarm processes, test processes
├── doc/            Project documentation
│   ├── R2/         R2 documentation
│   ├── R3/         R3 documentation
│   └── R4/         R4 documentation
├── make/           Build configuration
├── Makefile        Main build file
├── mpx.sh          QEMU launch script
└── kernel.bin      Compiled MPX kernel
```

## Documentation

Project documentation is located in the `doc/` directory.

Each completed module includes documentation covering system usage, implementation details, and team contributions.

The R3 and R4 documentation includes:

- User Manual
- Programmer's Manual
- Team Contributions
- HTML and Markdown versions
- Clickable tables of contents

Additional documentation covers the development environment, code layout, common errors, Git/SSH configuration, and x86 assembly.

## Development Environment

The project is written primarily in:

- C
- x86 Assembly

Development and testing use:

- GCC/Clang cross-compilation tools
- NASM
- GNU Binutils
- QEMU
- GDB
- Git/GitHub

## Releases

Completed releases are available on GitHub:

- [R1 Release](https://github.com/WVU-CS450/System32/releases/tag/R1)
- [R2 Release](https://github.com/WVU-CS450/System32/releases/tag/R2)
- [R3 Release](https://github.com/WVU-CS450/System32/releases/tag/R3)
- [R4 Release](https://github.com/WVU-CS450/System32/releases/tag/R4)

Each release uses a Git tag to preserve the corresponding version of the project for evaluation.

## Team

Developed by:

- Jake
- Tyler Anderson
- Finan Grmay
- Mawusi

CS 450 Operating Systems Structure  
West Virginia University

## Project Status

**R0 through R4 are complete.**

MPX currently supports interactive command handling, PCB management, cooperative process scheduling, context switching, and independent alarms.

The next development phases are R5 (Memory Management) and R6 (I/O and Final System Integration).

Dynamic memory deallocation is not fully implemented in R4 and is planned for R5. The project remains under active development.
