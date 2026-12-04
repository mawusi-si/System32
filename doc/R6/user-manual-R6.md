# MPX R6 — User Manual

**System32 — MPX Operating System**
**West Virginia University | CS 450: Operating Systems Structure**

**Module:** R6 — Interrupt-Driven I/O and Final System Integration
**Version:** R6 1.0
**Date:** December 3, 2026
**Release:** Final R6 implementation

**Team:** System32 — Finan, Jake, Tyler, Mawusi
**Prepared for:** CS 450 Module R6 assessment

*Final cumulative user guide for the MPX operating system, covering the complete R6 command interface, process management, alarms, integrated memory management, and interrupt-driven terminal I/O.*

---

<div style="break-after: page; page-break-after: always;"></div>

## Table of Contents

- [1. Introduction](#1-introduction)
- [2. Starting and Exiting MPX](#2-starting-and-exiting-mpx)
  - [2.1 Build and Start](#21-build-and-start)
  - [2.2 Leaving MPX](#22-leaving-mpx)
- [3. Understanding Processes and Queues](#3-understanding-processes-and-queues)
  - [3.1 System and user processes](#31-system-and-user-processes)
  - [3.2 Process states](#32-process-states)
  - [3.3 The four PCB queues](#33-the-four-pcb-queues)
  - [3.4 Cooperative scheduling](#34-cooperative-scheduling)
- [4. Command Reference](#4-command-reference)
  - [4.1 Quick-start exercise](#41-quick-start-exercise)
  - [4.2 Keyboard controls](#42-keyboard-controls)
- [5. Loading and Managing Test Processes](#5-loading-and-managing-test-processes)
  - [5.1 Load all five demonstration processes](#51-load-all-five-demonstration-processes)
  - [5.2 Load the processes suspended](#52-load-the-processes-suspended)
  - [5.3 Work with individual processes](#53-work-with-individual-processes)
  - [5.4 Change priority or delete a process](#54-change-priority-or-delete-a-process)
  - [5.5 Protected system processes](#55-protected-system-processes)
- [6. Creating and Using Alarms](#6-creating-and-using-alarms)
  - [6.1 Alarm command format](#61-alarm-command-format)
  - [6.2 Check the MPX clock first](#62-check-the-mpx-clock-first)
  - [6.3 Multiple independent alarms](#63-multiple-independent-alarms)
  - [6.4 Immediate alarms for testing](#64-immediate-alarms-for-testing)
  - [6.5 Check alarm cleanup](#65-check-alarm-cleanup)
  - [6.6 Invalid alarm input](#66-invalid-alarm-input)
- [7. Viewing and Managing PCB Queues](#7-viewing-and-managing-pcb-queues)
  - [7.1 Display Ready queues](#71-display-ready-queues)
  - [7.2 Display Blocked queues](#72-display-blocked-queues)
  - [7.3 Display everything](#73-display-everything)
  - [7.4 Inspect an individual PCB](#74-inspect-an-individual-pcb)
- [8. Date, Time, and Other Commands](#8-date-time-and-other-commands)
  - [8.1 Read and set time](#81-read-and-set-time)
  - [8.2 Read and set date](#82-read-and-set-date)
  - [8.3 Get assistance and version details](#83-get-assistance-and-version-details)
- [9. Viewing Memory Usage](#9-viewing-memory-usage)
  - [9.1 Integrated memory management](#91-integrated-memory-management)
  - [9.2 Inspect the initial heap](#92-inspect-the-initial-heap)
  - [9.3 Observe allocation and reclamation](#93-observe-allocation-and-reclamation)
- [10. Interrupt-Driven Terminal I/O](#10-interrupt-driven-terminal-io)
  - [10.1 Automatic I/O scheduling](#101-automatic-io-scheduling)
  - [10.2 Observe asynchronous output](#102-observe-asynchronous-output)
- [11. Shutdown Procedure](#11-shutdown-procedure)
- [12. Troubleshooting and Known Limitations](#12-troubleshooting-and-known-limitations)
- [13. Final System Verification](#13-final-system-verification)
  - [13.1 Runtime checks](#131-runtime-checks)
  - [13.2 Reproduce a basic acceptance test](#132-reproduce-a-basic-acceptance-test)
  - [13.3 Device driver verification](#133-device-driver-verification)

<div style="break-after: page; page-break-after: always;"></div>

## 1. Introduction

MPX is the educational operating system developed by Team System32 for CS 450 at West Virginia University. **R6 builds on, rather than replaces, the R1–R5 operating system.** It integrates interrupt-driven serial input and output with the existing command handler, RTC commands, process queues, cooperative scheduling, alarms, memory management and shutdown. READ and WRITE requests can block processes automatically until I/O completes; manual block and unblock commands are no longer available.

This guide describes the final R6 interface. Users interact through the COM1 terminal; MPX manages memory allocation and I/O scheduling internally. The command reference and practical exercises below are intended for a fresh QEMU session unless otherwise indicated. Earlier release manuals remain available in their respective repository folders.

## 2. Starting and Exiting MPX
### 2.1 Build and Start
From the project's root directory in the **Mac terminal**, use:

```bash
make clean
make
./mpx.sh
```

`make` compiles the project. Run `./mpx.sh` only after the build succeeds. The script starts MPX in QEMU.

A successful startup should include messages similar to the following after building the R6 version:

```text
klogv: Initializing MPX modules...
klogv: Starting Dispatcher...
Welcome to MPX R6 1.0. Type "help" for a list of commands.

MPX>
```

Enter MPX commands at the **`MPX>` prompt**, not at the Mac terminal prompt. The operating system may print dispatch or alarm messages between user commands. R6 supports keyboard echo, backspace, left/right arrow navigation and forward delete. Press Enter to submit the edited line. An alarm can print while MPX waits for keyboard input; if it interrupts a partially typed command, the displayed line may be disturbed.

### 2.2 Leaving MPX
Use `shutdown`, then confirm with `yes` (or `y`). A successful shutdown returns control to the Mac terminal. See [Section 11](#11-shutdown-procedure).

## 3. Understanding Processes and Queues
### 3.1 System and user processes
The two system processes introduced in R4 remain part of R6:

| Process | Purpose | Priority |
|---|---|---:|
| `comhand` | Reads commands and coordinates user interaction | 0 |
| `idle` | Yields when no higher-priority eligible process is available | 9 |

R3 demonstration processes and alarm processes run as **user processes**. The five demonstration processes and newly created alarms were observed with priority **1**.

The priority range is **0–9**; a lower number represents a higher scheduling priority in this MPX implementation. System processes are protected from commands that would suspend, delete, or change their priority.

### 3.2 Process states
- **Running:** The process currently using the CPU.

- **Ready:** The process can run when the dispatcher selects it.

- **Blocked:** The process is waiting for an event, such as completion of a serial READ or WRITE request. R6 automatically moves it to an eligible Ready state when I/O completes, preserving its suspension status.

- **Suspended:** An additional condition that prevents dispatch, whether the process is otherwise Ready or Blocked.

### 3.3 The four PCB queues
MPX maintains four distinct PCB queues:

1. **Ready Queue** — Ready and not suspended.

2. **Blocked Queue** — Blocked and not suspended.

3. **Suspended Ready Queue** — Ready but suspended.

4. **Suspended Blocked Queue** — Blocked and suspended.

`show all` also displays the **currently running process separately**. This display is not a fifth queue. Empty queues are labeled **`No processes.`**

### 3.4 Cooperative scheduling
The MPX scheduler retains R4 cooperative behavior: processes yield through `sys_req(IDLE)` and finish through `sys_req(EXIT)`. The command handler and other processes also relinquish the CPU when waiting for serial I/O. R6 uses interrupt-driven READ and WRITE requests; completing an I/O request makes its waiting process Ready (or Suspended Ready if suspended). For this reason, process output or alarm messages may appear between prompts and commands.

## 4. Command Reference
Enter `help` to display the supported commands; enter `help <command>` for help on an individual command when available.

| Command | Purpose |
|---|---|
| `help [command]` | Display the command list or help for one command. |
| `version` | Display the MPX version and compilation date. |
| `alarm hh:mm:ss <message>` | Create an independent alarm process. |
| `loadr3` | Load `proc1`–`proc5` as Ready processes, if not already loaded. |
| `loadr3 suspended` | Load `proc1`–`proc5` into Suspended Ready, if not already loaded. |
| `load <name>` | Load one named R3 test process. |
| `delete <name>` | Delete an eligible user PCB; blocked processes cannot be deleted. |
| `suspend <name>` | Suspend an eligible process. |
| `resume <name>` | Resume one suspended process. |
| `resume all` | Resume all suspended PCBs. |
| `set priority <name> <prio>` | Set an eligible process priority between 0 and 9. |
| `show pcb <name>` | Display one named PCB. |
| `show ready` | Display Ready and Suspended Ready queues. |
| `show blocked` | Display Blocked and Suspended Blocked queues. |
| `show all` | Display the running process and all four queues. |
| `get time` | Display the current RTC time. |
| `set time hh:mm:ss` | Set the RTC time in 24-hour format. |
| `get date` | Display the current RTC date. |
| `set date mm/dd/yy` | Set the RTC date. |
| `show allocated memory` | Display allocated heap blocks. |
| `show free memory` | Display available heap blocks. |
| `shutdown` | Ask for confirmation, then shut down MPX. |

**Current release:** The R6 command handler has no separate `yield`, `allocate memory`, `free memory`, `block`, or `unblock` commands. MPX handles scheduling, I/O blocking and unblocking, and process memory allocation/freeing internally. The two Show Memory commands remain available. Use the memory inspection commands in Section 9 to observe internal allocation and reclamation.

### 4.1 Quick-start exercise

After `make` and `./mpx.sh`, enter these commands at `MPX>`:

```text
version
help
show allocated memory
show free memory
show all
loadr3 suspended
show ready
show allocated memory
show free memory
```

The memory displays show allocations for the system processes and the additional PCBs and stacks created by loading suspended processes. Use `resume all` to allow the test processes to finish, or delete an eligible suspended process to observe memory reclamation.

### 4.2 Keyboard controls

| Key | Action |
|---|---|
| Printable characters | Insert text at the current cursor position. |
| Enter | Submit the command. |
| Backspace | Remove the character before the cursor. |
| Left / Right arrow | Move the cursor within the input line. |
| Delete | Remove the character at the cursor (terminal forward-delete sequence). |

For example, type `versoin`, use the arrow keys and Backspace to correct the spelling to `version`, and press Enter. MPX should display its version and compilation time. Command history is not implemented. If asynchronous output disturbs a partially typed line, finish editing carefully or erase the line and re-enter the command.

## 5. Loading and Managing Test Processes
### 5.1 Load all five demonstration processes
At the MPX prompt, enter:

```text
loadr3
show ready
```

Successful loading displays:

```text
5 R3 process(es) loaded.
```

The five processes are named `proc1`, `proc2`, `proc3`, `proc4`, and `proc5`. Because the command handler yields between commands, you may also see messages such as `dispatched proc1` or `exiting proc2`. The set and order of PCBs visible in `show ready` can change as processes execute.

### 5.2 Load the processes suspended
```text
loadr3 suspended
show ready
```

Newly loaded processes should appear under **SUSPENDED READY QUEUE** with `Suspended: Yes`.

To make those processes eligible to execute:

```text
resume all
show ready
```

After resumption, the processes should appear in the **READY QUEUE** until they execute or exit.

**Duplicate names:** If `proc4` or another demonstration process is still loaded, repeating `loadr3` or `loadr3 suspended` can report that the process already exists. Only processes with available names are created. For a full clean demonstration, start from a fresh MPX session or wait until the original demonstration processes have exited.

### 5.3 Work with individual processes
The following commands operate on eligible user processes:

```text
loadr3 suspended
show pcb proc1
resume proc1
show blocked
show ready
```

**Timing matters:** The demonstration processes can execute and finish quickly. A command may fail if its target has already exited. Loading processes with `loadr3 suspended` is useful when you need time to inspect or change them before they run. `show blocked` is still available, but users cannot manually block or unblock processes in R6.

### 5.4 Change priority or delete a process
From a fresh session, load the processes suspended before modifying them:

```text
loadr3 suspended
set priority proc1 3
show pcb proc1
delete proc1
```

Valid priority values are **0 through 9**. These commands apply to eligible user processes; protected system processes cannot be modified this way. R6 also rejects deletion of blocked processes to avoid deleting a PCB that may have an outstanding I/O request.

### 5.5 Protected system processes
Commands such as the following should be rejected:

```text
suspend idle
delete idle
set priority idle 1
```

MPX should reject these requests. Use `show pcb idle` to inspect the protected system process without modifying it.

## 6. Creating and Using Alarms
### 6.1 Alarm command format
```text
alarm hh:mm:ss <message>
```

- `hh` is an hour from `00` to `23`.

- `mm` and `ss` are minutes and seconds from `00` to `59`.

- `<message>` is required and can contain spaces.

- The message must contain **1–99 characters** after leading spaces are skipped.

- Each successful alarm is created as its own user process, named `alarm000`, `alarm001`, and so forth, using an available name.

### 6.2 Check the MPX clock first
```text
get time
```

Choose an alarm time using the **MPX RTC**, which may differ from the time displayed on your Mac.

For example, if MPX reports `18:10:00`, an alarm due later that evening could be created with:

```text
alarm 18:12:00 Review the project documentation
```

The alarm process periodically checks the RTC. When the current time reaches or passes its target, it displays its message and exits. In R6, an alarm can deliver output while the command handler is waiting for input; pressing Enter is not required. A fresh `MPX>` prompt follows the alarm message.

### 6.3 Multiple independent alarms
You may create more than one alarm:

```text
alarm 18:15:00 First scheduled reminder
alarm 18:16:00 Second scheduled reminder
show all
```

Times in these examples are illustrative; choose times appropriate for the current RTC value.

Each alarm has its own PCB and message. While waiting for its target time, an alarm uses `sys_req(IDLE)` to yield CPU execution. Other processes may run in between.

### 6.4 Immediate alarms for testing
The alarm implementation introduced in MPX treats an alarm time **earlier than or equal to the current time** as already due **today**. It does **not** schedule that time for tomorrow. For example, when the RTC is later than midnight, this test is eligible to trigger as soon as its alarm process runs:

```text
alarm 00:00:00 First alarm test message
alarm 00:00:00 Second alarm test message
```

Each successful alarm displays its assigned name and later prints a timestamp and the requested message. The timestamp indicates the actual trigger time, not the configured target. R6 can display alarm output while waiting for keyboard input; users do not need to press Enter to release a pending alarm message. A fresh prompt follows alarm output.

### 6.5 Check alarm cleanup
Use `show all` to observe alarm PCBs while they are waiting. After each alarm displays its message and exits, its PCB should no longer be present in the Ready queue.

### 6.6 Invalid alarm input
Examples of invalid inputs include:

```text
alarm 25:00:00 Invalid hour
alarm 12:70:00 Invalid minute
alarm 12:30:00
alarm 12-30-00 Wrong separators
```

MPX reports an input-format, time-range, or missing-message error. No valid alarm should be created from these commands.

## 7. Viewing and Managing PCB Queues
### 7.1 Display Ready queues
```text
show ready
```

Shows both the ordinary Ready queue and the Suspended Ready queue.

### 7.2 Display Blocked queues
```text
show blocked
```

Shows both the ordinary Blocked queue and the Suspended Blocked queue. These queues now reflect automatic blocking for I/O; their contents may change as interrupts complete requests.

### 7.3 Display everything
```text
show all
```

Illustrative queue display while the command handler is running:

```text
========== RUNNING PROCESS ==========
Name: comhand
Class: System
State: Running
Suspended: No
Priority: 0
========== READY QUEUE ==========
Name: idle
Class: System
State: Ready
Suspended: No
Priority: 9
========== BLOCKED QUEUE ==========
No processes.
========== SUSPENDED READY QUEUE ==========
No processes.
========== SUSPENDED BLOCKED QUEUE ==========
No processes.
```

The actual queue contents vary. `comhand` appears in the Running section while it processes the `show all` command; the idle process is typically Ready during that command.

### 7.4 Inspect an individual PCB
```text
show pcb idle
```

Displays its name, class, state, suspended status, and priority. Use the same command with the name of an existing user process.

## 8. Date, Time, and Other Commands
### 8.1 Read and set time
```text
get time
set time 14:30:00
get time
```

The time command uses **24-hour `hh:mm:ss` format**. Changing the RTC can affect when existing alarms become due, because alarms compare their target against the current RTC time.

### 8.2 Read and set date
```text
get date
set date 10/21/26
get date
```

The date-setting command uses **`mm/dd/yy` format**. Alarm scheduling in MPX compares **time of day**, not a specific calendar date.

### 8.3 Get assistance and version details
```text
help
help alarm
version
```

`version` prints the MPX release version and the build date/time. `help alarm` documents the alarm syntax and the behavior of already-passed times.

## 9. Viewing Memory Usage

### 9.1 Integrated memory management

MPX initializes a 50,000-byte managed heap. It allocates and releases process memory internally. Users can inspect the heap but cannot directly allocate or free arbitrary blocks from the command prompt.

| Command | Output |
|---|---|
| `show allocated memory` | Usable start address and payload size of each allocated block. |
| `show free memory` | Usable start address and payload size of each available block. |

Addresses are displayed in hexadecimal and sizes in bytes. Memory-control metadata consumes additional heap space and is not included in the displayed payload size.

### 9.2 Inspect the initial heap

From a fresh R6 session, enter:

```text
show allocated memory
show free memory
```

During the December 3 R6 testing, four allocated blocks were observed, with sizes of 72, 1,024, 72, and 1,024 bytes. These represent the PCBs and stacks of the two system processes. The initial free block contained 47,744 bytes. These are observed values for the tested build, not universal constants.

### 9.3 Observe allocation and reclamation

From a fresh session, enter the following commands individually:

```text
show free memory
loadr3 suspended
show allocated memory
show free memory
delete proc5
show allocated memory
show free memory
resume all
```

Wait until the remaining demonstration processes exit, then enter:

```text
show allocated memory
show free memory
```

Loading processes consumes heap space; deleting an eligible process and normal process exit release their allocations. Adjacent free blocks can merge. In the R6 regression testing, the heap returned to the observed initial free size of 47,744 bytes after test processes and alarms completed. Compare your final display with your own initial display rather than relying on specific addresses.

## 10. Interrupt-Driven Terminal I/O

### 10.1 Automatic I/O scheduling

R6 uses hardware interrupts to receive and transmit serial data. When a process requests input or output, the operating system can block that process while other eligible processes execute. Completion of the request makes the waiting process Ready, subject to its suspension status. No manual `block` or `unblock` command is required or supported.

Incoming characters are buffered when necessary, and the driver manages pending READ and WRITE requests internally. Users continue to interact with the same command prompt.

### 10.2 Observe asynchronous output

1. Enter `get time` and note the MPX clock.
2. Create an alarm for a short time in the future using `alarm hh:mm:ss <message>`.
3. Leave the command prompt waiting without pressing Enter.
4. Observe the alarm message when its time arrives and the alarm process is scheduled.
5. Enter `version` to confirm that the terminal remains usable.

The R6 regression test confirmed that an alarm could print without waiting for another command to be submitted. Output from different processes may appear between prompts; the system is cooperative rather than a real-time scheduler.

## 11. Shutdown Procedure
When you have finished using MPX, enter:

```text
shutdown
```

MPX asks:

```text
Shut down MPX? Type "yes" to confirm:
```

Type **`yes`** (or **`y`**) once and press Enter. The tested successful sequence was:

```text
MPX> shutdown
Shut down MPX? Type "yes" to confirm: yes
Exiting command handler...
klogv: Starting system shutdown procedure...
klogv: Halting CPU...
```

Control then returned to the Mac terminal.

Typing anything else cancels shutdown and returns to the MPX command loop. In R6, the serial device is closed during shutdown and the heap manager remains registered for internal PCB/stack allocation and cleanup. 

## 12. Troubleshooting and Known Limitations
| Symptom | Explanation or action |
|---|---|
| Mac reports `command not found: show` or `command not found: alarm`. | You are at the Mac shell, not `MPX>`. First build successfully and start `./mpx.sh`. |
| `make` fails with a compiler error. | Fix the reported source error and rerun `make`; do not assume MPX booted. |
| `loadr3 suspended` loads fewer than five processes. | Some test processes may already exist. The command prevents duplicate names. |
| An alarm does not appear immediately. | The command handler and other Ready processes must yield so the dispatcher can run it. |
| An alarm for an earlier time triggers immediately. | The implementation interprets earlier times as already due today, not tomorrow. |
| `delete idle` or `suspend idle` fails. | The system process is intentionally protected. |
| `block` or `unblock` is unrecognized. | These commands were removed in R6; I/O blocking is automatic. |
| Deleting a blocked user process fails. | R6 prevents deletion while a process is blocked, avoiding unsafe removal during pending I/O. |
| Alarm output appears while typing. | Serial output can arrive asynchronously. A fresh prompt is printed after an alarm, but partially typed input is not redrawn reliably. |
| Boot messages appear visually truncated. | Some startup lines appeared shortened in a GDB-assisted run; the tested session still reached the command prompt and shut down normally. |
| Shutdown is cancelled unexpectedly. | Confirm that the input is exactly `yes` or `y`, rather than duplicated text such as `yesyes`. |
| A PCB exits and you want to check memory reclamation. | In R6, use `show allocated memory` and `show free memory` before and after process deletion/exit. The free list should reflect reclaimed memory after eligible processes exit or are deleted. |

**Known limitations:** Scheduling is cooperative: processes must yield or exit to let another process run. Alarm scheduling is time-of-day based, not a next-day or recurring service. R6 demonstrations establish memory reclamation for the observed cases, but not exhaustive long-duration memory correctness. R6 keyboard editing does not provide command history; extreme input bursts and all simultaneous I/O edge cases have not been exhaustively tested.

## 13. Final System Verification

### 13.1 Runtime checks

The following summarizes the R6 tests performed on December 3, 2026. Examples elsewhere in this manual describe intended user workflows; the table distinguishes observed results from inherited functionality that was not independently retested in the final debugger run.

| Test area | Observed result |
|---|---|
| Build and startup | Kernel compiled, booted in QEMU, and displayed R6 1.0. |
| Command interface | Version, help, RTC reads, queue and memory displays, and invalid-command handling worked in regression testing. |
| Keyboard editing | Echo and editing tested; left/right navigation and delete reported working after the final editing change. |
| Process scheduling | All five R3 processes loaded, dispatched, and exited. |
| Process management | Suspended loading, priority change, eligible deletion, and resumption exercised. |
| Alarms | Alarm output appeared without requiring Enter; prompt returned. |
| Memory management | Free heap returned to the observed post-boot baseline after test processes and alarms completed. |
| Shutdown | Confirmation with `y` resulted in shutdown messages and return to the host terminal. |

### 13.2 Reproduce a basic acceptance test

From a fresh MPX session, use `version`, `help`, `show all`, and the two memory display commands. Then execute the exercises in Sections 5, 6, 9, and 10. End with `shutdown` and confirm with `y`. Allow processes to complete before starting another exercise. This is a suggested acceptance sequence, not a claim that every command in the manual was retested in that exact order.

### 13.3 Device driver verification

GDB function-entry breakpoints confirmed execution of all eight driver routines: `serial_open`, `serial_read`, `serial_write`, `serial_isr`, `serial_interrupt`, `serial_input_interrupt`, `serial_output_interrupt`, and `serial_close`. The debugger-assisted run also confirmed that all five test processes exited and the system terminated normally.

These results confirm that the tested paths execute. They do not establish correctness for every possible interrupt ordering, input burst, concurrent request, or prolonged workload. See the companion R6 Programmer's Manual for implementation details.

---

**End of MPX R6 User Manual**
