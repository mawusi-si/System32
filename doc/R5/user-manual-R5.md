# MPX R5 — User Manual

**System32 — MPX Operating System**
**West Virginia University | CS 450: Operating Systems Structure**

**Module:** R5 — Memory Management
**Version:** R5 1.0 (Phase 2)
**Date:** November 10, 2026
**Release:** Integrated memory manager — final R5 build

**Team:** System32 — Finan, Jake, Tyler, Mawusi
**Prepared for:** CS 450 Module R5 assessment

*Cumulative manual covering R1–R4 features, R5 Phase 1 historical testing, and verified R5 Phase 2 functionality. The `R5-Part1` tag preserves the Phase 1 user commands; this manual describes the integrated `R5-Part2` build.*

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
  - [4.1 R5 Phase 2 quick-start (current build)](#41-r5-phase-2-quick-start-current-build)
  - [4.2 Historical Phase 1 quick-start (`R5-Part1` only)](#42-historical-phase-1-quick-start-r5-part1-only)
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
- [9. Shutdown Procedure](#9-shutdown-procedure)
- [10. Troubleshooting and Known Limitations](#10-troubleshooting-and-known-limitations)
- [11. Verification Examples](#11-verification-examples)
  - [11.1 Dispatcher and queues](#111-dispatcher-and-queues)
  - [11.2 Alarm execution](#112-alarm-execution)
  - [11.3 Suspension and resumption](#113-suspension-and-resumption)
  - [11.4 System-process protection](#114-system-process-protection)
  - [11.5 Clean shutdown](#115-clean-shutdown)
- [12. R5 Memory Management — Phase 1 (Historical `R5-Part1` Release)](#12-r5-memory-management--phase-1-historical-r5-part1-release)
  - [12.1 Purpose and Initial State](#121-purpose-and-initial-state)
  - [12.2 Phase 1 Command Reference](#122-phase-1-command-reference)
  - [12.3 Example: Allocate and Inspect Blocks](#123-example-allocate-and-inspect-blocks)
  - [12.4 Example: Freeing and Merging Blocks](#124-example-freeing-and-merging-blocks)
  - [12.5 Errors and Reuse](#125-errors-and-reuse)
  - [12.6 Phase 1 Verification Summary](#126-phase-1-verification-summary)
- [13. R5 Phase 2 — Integrated Memory Management](#13-r5-phase-2--integrated-memory-management)
  - [13.1 What changed between the releases](#131-what-changed-between-the-releases)
  - [13.2 Read heap lists at boot](#132-read-heap-lists-at-boot)
  - [13.3 Load, delete, and reuse process memory](#133-load-delete-and-reuse-process-memory)
  - [13.4 Test R4 process scheduling and alarms](#134-test-r4-process-scheduling-and-alarms)
  - [13.5 Phase 2 verification results](#135-phase-2-verification-results)
  - [13.6 Limits of the verification](#136-limits-of-the-verification)

<div style="break-after: page; page-break-after: always;"></div>

## 1. Introduction

MPX is the educational operating system developed by Team System32 for CS 450 at West Virginia University. **R5 builds on, rather than replaces, the R1–R4 operating system.** This manual therefore includes the retained serial/RTC commands, processes and queues, context switching, cooperative scheduling, alarms, system-process protections, and shutdown, as well as R5 dynamic memory management.

The released system has two distinct R5 checkpoints:

- **`R5-Part1` — standalone heap:** a 50,000-byte heap, free and allocated Memory Control Block (MCB) lists, first-fit allocation, deallocation, and four direct memory demonstration commands. Phase 1 was tested and preserved in its own Git tag.
- **`R5-Part2` — integrated heap (this manual's current command interface):** registers the allocation and free routines for internal MPX process memory, removes direct `allocate memory` and `free memory` commands, and retains `show allocated memory` and `show free memory`. Process, alarm, and shutdown regression tests were run in QEMU on November 10, 2026.

The inherited functionality remains available: COM1 serial interaction, RTC date/time, `comhand` and `idle` system processes, R3 test processes `proc1`–`proc5`, four PCB queues, cooperative `IDLE`/`EXIT` scheduling, independent R4 alarms, and confirmed shutdown.

**How to read this manual:** Sections 2–11 explain the cumulative, current MPX user experience and retain earlier R4 examples where indicated. Section 12 records **historical Phase 1-only commands** so the first release can be reproduced; do not enter those commands expecting them to work in Phase 2. Section 13 contains **verified integrated Phase 2** usage and measurements. Observed memory addresses and timing may differ between QEMU sessions.

## 2. Starting and Exiting MPX
### 2.1 Build and Start
From the project's root directory in the **Mac terminal**, use:

```bash
make
./mpx.sh
```

`make` compiles the project. Run `./mpx.sh` only after the build succeeds. The script starts MPX in QEMU.

A successful startup should include messages similar to the following after building the R5 version:

```text
klogv: Initializing MPX modules...
klogv: Starting Dispatcher...
Welcome to MPX R5 1.0. Type "help" for a list of commands.
IDLE PROCESS EXECUTING.
MPX>
```

Enter MPX commands at the **`MPX>` prompt**, not at the Mac terminal prompt. The operating system may print dispatch or idle-process messages between user commands.

### 2.2 Leaving MPX
Use `shutdown`, then confirm with `yes` (or `y`). A successful shutdown returns control to the Mac terminal. See [Section 9](#9-shutdown-procedure).

## 3. Understanding Processes and Queues
### 3.1 System and user processes
The two system processes introduced in R4 remain part of R5:

| Process | Purpose | Priority |
|---|---|---:|
| `comhand` | Reads commands and coordinates user interaction | 0 |
| `idle` | Prints an idle message and yields when scheduled | 9 |

R3 demonstration processes and alarm processes run as **user processes**. The five demonstration processes and newly created alarms were observed with priority **1**.

The priority range is **0–9**; a lower number represents a higher scheduling priority in this MPX implementation. System processes are protected from commands that would block, suspend, delete, or change their priority.

### 3.2 Process states
- **Running:** The process currently using the CPU.

- **Ready:** The process can run when the dispatcher selects it.

- **Blocked:** The process is not eligible to run until it is unblocked.

- **Suspended:** An additional condition that prevents dispatch, whether the process is otherwise Ready or Blocked.

### 3.3 The four PCB queues
MPX maintains four distinct PCB queues:

1. **Ready Queue** — Ready and not suspended.

2. **Blocked Queue** — Blocked and not suspended.

3. **Suspended Ready Queue** — Ready but suspended.

4. **Suspended Blocked Queue** — Blocked and suspended.

`show all` also displays the **currently running process separately**. This display is not a fifth queue. Empty queues are labeled **`No processes.`**

### 3.4 Cooperative scheduling
The MPX scheduler retains R4 cooperative behavior: processes yield through `sys_req(IDLE)` and finish through `sys_req(EXIT)`. After individual MPX commands, the command handler yields so another eligible process can run. For this reason, process output or alarm messages may appear between prompts and commands.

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
| `delete <name>` | Delete an eligible PCB. |
| `block <name>` | Move an eligible process to a Blocked queue. |
| `unblock <name>` | Move an eligible blocked process to a Ready queue. |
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

**Current release:** The R5 Phase 2 command handler has no separate `yield`, `allocate memory`, or `free memory` commands. The handler yields automatically, and MPX allocates/frees process memory internally. The two Show Memory commands remain available. See Section 12 only when running the **older `R5-Part1` tag**.

### 4.1 R5 Phase 2 quick-start (current build)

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

The first two memory displays show allocations made automatically for `comhand` and `idle`. Loading the five suspended R3 processes adds their PCBs and stacks; subsequent memory displays show the change. Sections 5–11 cover the inherited process, queue, RTC, alarm, and shutdown commands, and Section 13 contains the verified Phase 2 allocation/free/reuse exercise.

### 4.2 Historical Phase 1 quick-start (`R5-Part1` only)

**Only on the tagged Phase 1 build**, the standalone heap can be tested by entering:

```text
show free memory
show allocated memory
allocate memory 100
show allocated memory
show free memory
```

Record the returned hexadecimal address and then enter `free memory <that-hex-address>` to inspect coalescing. In Phase 1, the unused heap initially appeared as one 50,000-byte free block with an empty allocated list. Invalid or oversized allocations and invalid/double frees were rejected in the tested session. **These two direct mutation commands are absent from Phase 2.**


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
load proc1
show pcb proc1
suspend proc1
show ready
resume proc1
block proc1
show blocked
unblock proc1
show ready
```

**Timing matters:** The demonstration processes can execute and finish quickly. A command may fail if its target has already exited. Loading a process suspended is useful when you need time to inspect or change it before it runs.

### 5.4 Change priority or delete a process
Examples:

```text
set priority proc1 3
show pcb proc1
delete proc1
```

Valid priority values are **0 through 9**. These commands apply to eligible user processes; protected system processes cannot be modified this way.

### 5.5 Protected system processes
Commands such as the following should be rejected:

```text
block idle
suspend idle
delete idle
set priority idle 1
```

The corresponding observed messages include:

```text
Error: system process cannot be blocked.
Error: system processes cannot be suspended.
Error: system processes cannot be deleted.
Error: system process priority cannot be changed.
```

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

The alarm process periodically checks the RTC. When the current time reaches or passes its target, it displays its message and exits.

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
R4 treats an alarm time **earlier than or equal to the current time** as already due **today**. It does **not** schedule that time for tomorrow. For example, when the RTC is later than midnight, this test is eligible to trigger as soon as its alarm process runs:

```text
alarm 00:00:00 First alarm test message
alarm 00:00:00 Second alarm test message
```

In the tested R4 session, the output included:

```text
Created alarm000.
Created alarm001.
Alarm at 18:03:35: First alarm test message
Alarm at 18:04:18: Second alarm test message
```

The timestamp shows the **actual trigger time**, not the configured target. Alarm messages may arrive after intervening commands because the dispatcher must schedule the alarm processes.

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

Shows both the ordinary Blocked queue and the Suspended Blocked queue.

### 7.3 Display everything
```text
show all
```

Example from a clean R4 session:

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

The date-setting command uses **`mm/dd/yy` format**. Alarm scheduling in this R4 implementation compares **time of day**, not a specific calendar date.

### 8.3 Get assistance and version details
```text
help
help alarm
version
```

`version` prints the MPX release version and the build date/time. `help alarm` documents the alarm syntax and the behavior of already-passed times.

## 9. Shutdown Procedure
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

Typing anything else cancels shutdown and returns to the MPX command loop. In the **current Phase 2 build**, the heap manager is already registered for internal PCB/stack allocation and cleanup. The separate, direct user-level memory commands belonged only to `R5-Part1`.

## 10. Troubleshooting and Known Limitations
| Symptom | Explanation or action |
|---|---|
| Mac reports `command not found: show` or `command not found: alarm`. | You are at the Mac shell, not `MPX>`. First build successfully and start `./mpx.sh`. |
| `make` fails with a compiler error. | Fix the reported source error and rerun `make`; do not assume MPX booted. |
| `loadr3 suspended` loads fewer than five processes. | Some test processes may already exist. The command prevents duplicate names. |
| An alarm does not appear immediately. | The command handler and other Ready processes must yield so the dispatcher can run it. |
| An alarm for an earlier time triggers immediately. | The implementation interprets earlier times as already due today, not tomorrow. |
| `delete idle`, `block idle`, or similar commands fail. | The system process is intentionally protected. |
| Shutdown is cancelled unexpectedly. | Confirm that the input is exactly `yes` or `y`, rather than duplicated text such as `yesyes`. |
| A PCB exits and you want to check memory reclamation. | In Phase 2, use `show allocated memory` and `show free memory` before and after process deletion/exit. The verified `proc1` test reclaimed and reused its PCB/stack allocations. |

**Carried-forward limitations:** Scheduling is cooperative: processes must yield or exit to let another process run. Alarm scheduling is time-of-day based, not a next-day or recurring service. Phase 2 demonstrations establish PCB/stack reclamation for the observed cases, but not exhaustive long-duration memory correctness.

## 11. Verification Examples
The examples below were originally exercised on the **R4 build** and are retained as a cumulative reference. Core versions of the same operations—queue display, suspended loading/resumption, independent alarms, `idle` protection, and shutdown—were **also observed to work in the R5 Phase 2 integrated build** (Section 13). Exact demonstration messages, process counts, and timing differ by run.

### 11.1 Dispatcher and queues
```text
show all
loadr3
show all
```

Observed behavior: `comhand` appeared as Running; `idle` appeared Ready; all four queue headers printed; the five test processes were loaded and dispatched across successive commands.

### 11.2 Alarm execution
```text
get time
alarm 00:00:00 First alarm test message
alarm 00:00:00 Second alarm test message
show all
```

Observed behavior: both alarms were created with separate PCB names; both full multiword messages printed; both alarms disappeared from the Ready queue after completing.

### 11.3 Suspension and resumption
```text
loadr3 suspended
show ready
resume all
show ready
```

Observed behavior: eligible processes were placed in Suspended Ready and then moved to Ready upon resumption. During the recorded test, three new processes were created because the other two were still loaded.

### 11.4 System-process protection
```text
block idle
suspend idle
delete idle
set priority idle 1
show pcb idle
```

Observed behavior: modification attempts were rejected, and the idle PCB remained a Ready system process at priority 9.

### 11.5 Clean shutdown
```text
shutdown
```

Observed behavior: entering `yes` at the confirmation prompt printed the shutdown messages and returned to the Mac terminal.

---

## 12. R5 Memory Management — Phase 1 (Historical `R5-Part1` Release)

### 12.1 Purpose and Initial State

R5 Phase 1 provided a **50,000-byte managed heap** for direct user-command testing **before system allocator registration**. The following transcript applies to **`R5-Part1` only**, not to the current integrated release:

```text
MPX> show free memory
Start address: 0x0D000010
Size: 50000
MPX> show allocated memory
```

The allocated list is initially empty; the free list initially contains one block. The hexadecimal addresses shown here were **observed in a specific test session** and may vary on another run.

### 12.2 Phase 1 Command Reference

| Command | Input | Behavior |
|---|---|---|
| `allocate memory <size>` | Requested byte count in decimal | Allocates a block and prints its usable start address in hexadecimal; prints an error on failure. |
| `free memory <hex-address>` | An allocated block's usable start address in hexadecimal | Returns the block to the free list, merging adjacent free blocks where possible. |
| `show allocated memory` | None | Lists each allocated block's usable start address (hexadecimal) and size (decimal). |
| `show free memory` | None | Lists each free block's usable start address (hexadecimal) and size (decimal). |

Use the **returned usable memory address**, not the address of the block's Memory Control Block (MCB), when calling `free memory`. In the tested implementation, allocation requests are rounded up to multiples of 8 bytes.

### 12.3 Example: Allocate and Inspect Blocks

The following test commands ran successfully:

```text
MPX> allocate memory 100
Memory allocated successfully.
Address: 0x0D000010
MPX> allocate memory 200
Memory allocated successfully.
Address: 0x0D000088
MPX> allocate memory 300
Memory allocated successfully.
Address: 0x0D000160
MPX> show allocated memory
Start address: 0x0D000010
Size: 104
Start address: 0x0D000088
Size: 200
Start address: 0x0D000160
Size: 304
MPX> show free memory
Start address: 0x0D0002A0
Size: 49344
```

The 100-byte request appears as 104 bytes and the 300-byte request as 304 bytes because of 8-byte alignment. The remaining free size also accounts for the MCB headers used when splitting blocks.

### 12.4 Example: Freeing and Merging Blocks

Using the addresses from the example above, the blocks were freed in this order:

```text
MPX> free memory 0x0D000088
Memory freed successfully.
MPX> free memory 0x0D000010
Memory freed successfully.
MPX> show free memory
Start address: 0x0D000010
Size: 320
Start address: 0x0D0002A0
Size: 49344
MPX> free memory 0x0D000160
Memory freed successfully.
MPX> show free memory
Start address: 0x0D000010
Size: 50000
MPX> show allocated memory
```

This confirms that previously split blocks were merged into one free block in the observed test. The empty `show allocated memory` output indicates there were no remaining allocated blocks in this test heap.

### 12.5 Errors and Reuse

The following error cases were tested:

| Command | Observed result |
|---|---|
| `allocate memory 0` | Rejected as an invalid memory size. |
| `allocate memory 60000` | Rejected because the requested block could not be allocated. |
| `free memory 0x0D000160` (after it was already freed) | Rejected: address is not the start of an allocated block. |
| `free memory 0x12345678` | Rejected: address is not the start of an allocated block. |

After the entire heap was freed and merged, `allocate memory 50000` succeeded and returned `0x0D000010` in the same session. The allocated list then showed one 50,000-byte block and the free list was empty. This demonstrates **full-heap reuse for the tested sequence**, not an exhaustive memory stress test.

### 12.6 Phase 1 Verification Summary

| Area | Result |
|---|---|
| Kernel compilation and boot | Passed |
| Heap initialization | Passed |
| Three allocations and list displays | Passed |
| Block splitting and 8-byte alignment | Passed |
| Deallocation and adjacent-block merging | Passed |
| Invalid allocation and free requests | Passed |
| Recovery and reuse of full 50,000-byte heap | Passed |
| Use of heap for MPX internal PCB/stack allocations | **Not part of the historical Phase 1 checkpoint; demonstrated in Phase 2** |
| R1–R4 integration regression tests | **Not part of the historical Phase 1 checkpoint; selected cases were verified in Phase 2** |

## 13. R5 Phase 2 — Integrated Memory Management

### 13.1 What changed between the releases

Phase 2 retains all supported R1–R4 commands and introduces transparent internal heap use. `kernel/kmain.c` initializes the heap and immediately registers `allocate_memory()` and `free_memory()` using `sys_set_heap_functions()` **before** creating `comhand` and `idle`.

| Memory command | `R5-Part1` | Integrated `R5-Part2` |
|---|---|---|
| `allocate memory <size>` | Available for standalone test | **Removed**; reports unrecognized command |
| `free memory <hex-address>` | Available for standalone test | **Removed**; reports unrecognized command |
| `show allocated memory` | Available | **Available**; inspect system allocations |
| `show free memory` | Available | **Available**; inspect free blocks |

For normal Phase 2 use, interact with memory indirectly by creating, deleting, and completing processes rather than typing direct allocation/free commands.

### 13.2 Read heap lists at boot

On a fresh verified QEMU boot, the two system processes caused four allocated blocks, displayed as their usable addresses and payload sizes:

```text
MPX> show allocated memory
Start address: 0x0D000010
Size: 48
Start address: 0x0D000050
Size: 1024
Start address: 0x0D000460
Size: 48
Start address: 0x0D0004A0
Size: 1024

MPX> show free memory
Start address: 0x0D0008B0
Size: 47792
```

Each process has an observed 48-byte PCB block and a 1,024-byte stack block. `Size` denotes *usable payload bytes*, not a total including MCB headers. These addresses are **examples from the observed November 10 run**, not fixed addresses to type into commands.

### 13.3 Load, delete, and reuse process memory

This Phase 2 test was performed successfully:

```text
loadr3 suspended
show allocated memory
show free memory
delete proc1
show allocated memory
show free memory
load proc1
show allocated memory
show free memory
resume all
show all
```

**Observed outcomes:**

1. `loadr3 suspended` created five user PCBs and stacks; remaining free memory was **42,272 bytes**.
2. `delete proc1` released its PCB and stack. The free list contained a **1,088-byte** block beginning at `0x0D0008B0` plus the remaining free region. This is 48 + 1,024 payload bytes and 16 bytes of reclaimed internal header space.
3. `load proc1` reused the original PCB and stack payload addresses `0x0D0008B0` and `0x0D0008F0`.
4. `resume all` resumed the other **four** suspended processes; the dispatcher ran the processes as commands and yields continued.
5. After the demonstration processes and alarm processes exited, `show free memory` returned to **one block of 47,792 bytes** at `0x0D0008B0`, matching the initial post-boot state.

Because this is a cooperative system, a Ready process may run or finish between two prompts. Observe the list changes alongside process messages rather than expecting every snapshot to show the same processes.

### 13.4 Test R4 process scheduling and alarms

The inherited R4 commands still operate with the integrated R5 allocator:

```text
get time
get date
alarm 00:00:00 R5 first alarm test
alarm 00:00:00 R5 second alarm test
show all
show allocated memory
show free memory
block idle
suspend idle
delete idle
set priority idle 1
```

In the verified session, `alarm000` and `alarm001` were both created, scheduled separately, and delivered their complete messages at **19:53:40**. The four attempts to change `idle` were rejected as protected system-process operations. Both alarms disappeared from the queues after exiting, and the heap returned to its post-boot free state after the remaining test processes ended.

When using `00:00:00` as a test alarm target, confirm the RTC is later than midnight: an earlier target time is treated as already due on the current day, not tomorrow.

### 13.5 Phase 2 verification results

| Test | November 10, 2026 observation |
|---|---|
| Kernel compiled and linked | Passed |
| Boot/version/Help menu | `MPX R5 1.0`; Phase 2 memory command list correct |
| Direct Allocate/Free user commands | Both rejected as unrecognized |
| Show Allocated/Free commands | Both returned heap lists |
| Internal system process allocation | Two PCBs and two stacks visible after boot |
| Five suspended R3 processes | Successfully loaded |
| PCB deletion and adjacent free-block merging | `proc1` deletion produced 1,088-byte free block |
| First-fit reuse | Reloaded `proc1` reused its earlier addresses |
| Scheduling/resume | Four remaining processes resumed and dispatched |
| RTC reads | `get time` and `get date` returned values |
| Independent alarms | Two alarms created, fired, and exited |
| Protected `idle` process | Block, suspend, delete, and priority change rejected |
| Process/alarm memory reclamation | Free heap returned to 47,792-byte post-boot state |
| Shutdown | Confirmed `yes`; kernel logged shutdown/halt and returned to Mac shell |

### 13.6 Limits of the verification

This transcript supports **functional correctness for the cases tested**, including real PCB and stack allocation/free/reuse with ordinary R1–R4 use. It does not prove correctness for every allocation ordering, arbitrary memory exhaustion, corrupted pointers, or long-running stress. For the internal allocator design and implementation, consult the companion **R5 Programmer's Manual**.

---

**End of MPX R5 User Manual**
