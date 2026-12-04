# System32 - MPX Operating System

System32 is our implementation of the MPX operating system developed for CS 450 Operating Systems Structure at West Virginia University.

MPX is developed incrementally in C and x86 assembly to demonstrate fundamental operating system concepts.

## Project Progress

| Release | Focus | Status |
|---|---|---|
| R0 | Kernel setup and development environment | Complete |
| R1 | Command handler and serial I/O | Complete |
| R2 | Process Control Blocks and process queues | Complete |
| R3 | Process loading, dispatching, and context switching | Complete |
| R4 | Cooperative scheduling and independent alarms | Complete |
| R5 | Dynamic memory management | Complete |
| R6 | Interrupt-driven I/O and final system integration | Complete |

## System Features

- Kernel initialization and interrupt handling
- Interactive command handler
- Interrupt-driven serial input and output
- Keyboard echo, backspace, cursor navigation, and line editing
- Process Control Blocks (PCBs)
- Ready, Blocked, Suspended Ready, and Suspended Blocked queues
- Process priorities and cooperative scheduling
- Process suspension and resumption
- Automatic process blocking and unblocking
- System calls: READ, WRITE, IDLE, and EXIT
- Independent alarm processes
- Dynamic heap allocation and deallocation
- Device Control Blocks (DCBs)
- I/O Control Blocks (IOCBs)
- Independent READ and WRITE request queues
- Serial input ring buffer
- System shutdown with confirmation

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

### Process Management

```text
load <name>
loadr3
loadr3 suspended
delete <name>
suspend <name>
resume <name>
resume all
set priority <name> <priority>
show pcb <name>
show ready
show blocked
show all
```

Priority values range from 0 to 9, with 0 being the highest priority.

The manual block and unblock commands were removed in R6 because process blocking and unblocking are managed automatically by the I/O scheduler.

### Memory Management

```text
show allocated memory
show free memory
```

MPX initializes a 50,000-byte heap and supports dynamic memory allocation, deallocation, and free-block merging.

### Alarm Commands

```text
alarm hh:mm:ss <message>
```

Example:

```text
alarm 18:30:00 Complete the assignment
```

Alarms run independently and display their messages without requiring keyboard interaction. Times use the 24-hour clock.

## Building MPX

From the repository root:

```bash
make clean
make
```

This produces the executable kernel:

```text
kernel.bin
```

## Running MPX

```bash
./mpx.sh
```

After initialization, MPX displays:

```text
Welcome to MPX R6 1.0. Type "help" for a list of commands.

MPX>
```

To shut down the system:

```text
shutdown
```

Enter `yes` or `y` to confirm.

## Debugging

Start QEMU with execution paused:

```bash
./mpx.sh -S
```

In a separate terminal:

```bash
i386-elf-gdb kernel.bin
```

Connect to QEMU:

```text
target remote localhost:1234
```

## R6 Testing

The final implementation was tested using QEMU and GDB.

Runtime testing included:

- System initialization and shutdown
- Command execution and keyboard editing
- Concurrent process execution
- Process suspension, resumption, and deletion
- Memory allocation and reclamation
- Independent alarm execution
- Serial input and output

The following device driver functions were verified using GDB breakpoints:

- serial_open
- serial_close
- serial_read
- serial_write
- serial_isr
- serial_interrupt
- serial_input_interrupt
- serial_output_interrupt

All eight functions were observed executing during testing.

## Project Structure

```text
System32/
├── include/        Header files and interfaces
├── kernel/         Kernel and device driver implementation
├── lib/            Shared library functions
├── user/           Command handler and user processes
├── documents/      Project documentation
├── make/           Build configuration
├── Makefile        Main build file
├── mpx.sh          QEMU launch script
└── kernel.bin      Compiled MPX kernel
```

## Documentation

Project documentation is located in the `documents/` directory.

Documentation includes:

- User's Manual
- Programmer's Manual
- Team Contributions Report

## Development Environment

- C
- x86 Assembly
- Clang/GCC
- NASM
- GNU Binutils
- QEMU
- GDB
- Git and GitHub

## Releases

Project releases are available on the GitHub Releases page:

https://github.com/WVU-CS450/System32/releases

Each release uses a Git tag to preserve the corresponding version of the project for evaluation.

## Team

- Jake
- Tyler Anderson
- Finan Grmay
- Mawusi

CS 450 Operating Systems Structure  
West Virginia University

## Project Status

R0 through R6 implementation is complete.

The final R6 implementation integrates process management, memory management, cooperative scheduling, interrupt-driven serial I/O, and independent alarms into a functioning MPX operating system.

