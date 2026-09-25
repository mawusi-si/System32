#System32 - MPX Operating System

System32 is our implementation of the MPX operating system developed for CS 450 Operating Systems Structure at West Virginia University.

The project is developed incrementally throughout the semester. Each release adds new operating system functionality, including command handling, process control, scheduling, memory management, and I/O.

## Project Goals

The goal of MPX is to build and understand the major components of an operating system by implementing them directly in C and x86 assembly.

Throughout the project, we work with concepts including:

- Kernel initialization
- Serial I/O
- System calls
- Process Control Blocks (PCBs)
- Process queues
- Process scheduling
- Memory management
- Interrupts
- Device I/O

## Project Progress

| Release | Focus | Status |
|---|---|---|
| R0 | Kernel setup and development environment | Complete |
| R1 | Command handler and serial I/O | Complete |
| R2 | Process Control Blocks and process queues | In Progress |
| R3 | Process loading and context switching | Upcoming |
| R4 | Process scheduling and system calls | Upcoming |
| R5 | Memory management | Upcoming |
| R6 | I/O and final system integration | Upcoming |

## Current Features

The system currently supports:

- Serial terminal input and output
- Interactive MPX command handler
- System version information
- Date and time commands
- System shutdown
- PCB creation and management
- Ready and blocked process queues
- Process priorities
- Process suspension and resumption
- Process blocking and unblocking
- Process information display
- User and system process classes
- Command validation and error handling

## R2 Process Management Commands

```text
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
```

Priority values range from `0` to `9`, where `0` is the highest priority.

Process classes:

```text
0 = User Process
1 = System Process
```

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

After booting, MPX provides an interactive command prompt:

```text
Welcome to MPX R2 1.0. Type "help" for a list of commands.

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
help create
```

## Project Structure

```text
System32/
├── include/        Header files and interfaces
├── kernel/         Kernel-level functionality
├── lib/            Shared library functions
├── user/           User-space and command-handler code
├── doc/            Project documentation
├── make/           Build configuration
├── Makefile        Main build file
├── mpx.sh          QEMU launch script
└── kernel.bin      Compiled MPX kernel
```

## Documentation

Additional project documentation is located in the `doc/` directory.

This includes:

- User Manual
- Programmer Manual
- Contributions
- Development environment setup
- Code layout
- Common errors
- Git/SSH configuration
- x86 assembly information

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

## Team

Developed as part of the CS 450 Operating Systems Structure course at West Virginia University.

## Project Status

MPX is currently under active development. Features and documentation will continue to change as additional project releases are completed.
