# MPX R4 — User Manual

**Project:** MPX Operating System  
**Module:** R4 — System Processes and Alarms  
**Course:** CS 450 — Operating Systems Structure  
**Version:** R4 1.0  
**Date:** October 21, 2026

---

## Table of Contents

- [1. Introduction](#1-introduction)
- [2. Starting and Exiting MPX](#2-starting-and-exiting-mpx)
  - [2.1 Build and start](#21-build-and-start)
  - [2.2 Leaving MPX](#22-leaving-mpx)
- [3. Understanding Processes and Queues](#3-understanding-processes-and-queues)
  - [3.1 System and user processes](#31-system-and-user-processes)
  - [3.2 Process states](#32-process-states)
  - [3.3 The four PCB queues](#33-the-four-pcb-queues)
  - [3.4 Cooperative scheduling](#34-cooperative-scheduling)
- [4. Command Reference](#4-command-reference)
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

## 1. Introduction

MPX is an educational operating system developed for CS 450. Module R4 extends the earlier process-control and dispatching features by running the command handler as a scheduled system process, introducing a dedicated idle process, and allowing users to create independent alarm processes.

With R4, users can:

- Enter commands through the MPX command prompt while other processes are scheduled.
- Load the five demonstration processes (`proc1` through `proc5`).
- Inspect processes in the Ready, Blocked, Suspended Ready, and Suspended Blocked queues.
- Suspend, resume, block, unblock, and otherwise manage eligible user processes.
- Schedule independent alarms with messages containing spaces.
- View or adjust the real-time clock (RTC) date and time.
- Shut down MPX through a confirmation prompt.

**What changed from R3:** In R4, the command handler (`comhand`) is a scheduled system process rather than simply the caller to which control returns after testing. The idle process runs when it is selected by the scheduler. The R4 command loop yields automatically; users no longer need a separate `yield` command.

## 2. Starting and Exiting MPX

### 2.1 Build and start

From the project's root directory in the **Mac terminal**, use:

```bash
make
./mpx.sh
```

`make` compiles the project. Run `./mpx.sh` only after the build succeeds. The script starts MPX in QEMU.

A successful startup includes messages similar to:

```text
klogv: Initializing MPX modules...
klogv: Starting Dispatcher...
Welcome to MPX R4 1.0. Type "help" for a list of commands.
IDLE PROCESS EXECUTING.

MPX>
```

Enter MPX commands at the **`MPX>` prompt**, not at the Mac terminal prompt. The operating system may print dispatch or idle-process messages between user commands.

### 2.2 Leaving MPX

Use `shutdown`, then confirm with `yes` (or `y`). A successful shutdown returns control to the Mac terminal. See [Section 9](#9-shutdown-procedure).

## 3. Understanding Processes and Queues

### 3.1 System and user processes

R4 starts two system processes:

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

R4 processes yield through `sys_req(IDLE)` and finish through `sys_req(EXIT)`. After individual MPX commands, the command handler yields so another eligible process can run. For this reason, process output or alarm messages may appear between prompts and commands.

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
| `shutdown` | Ask for confirmation, then shut down MPX. |

**Important:** R4 does **not** list a separate `yield` command. Its command handler yields automatically.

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

Typing anything else cancels shutdown and returns to the MPX command loop. MPX removes processes from its queues during confirmed shutdown; full memory deallocation is not yet provided by the R4 memory-management facilities.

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
| The PCB is gone after exit, but memory is not reclaimed. | R4 does not yet have the fully functioning allocator/free routines planned for R5. |

**R4 limitations:** Scheduling is cooperative: processes must yield or exit for other processes to run. Alarm scheduling is time-of-day based and is not a next-day or recurring-alarm service. The R4 implementation can remove completed processes from its queues without fully reclaiming all allocated process memory; this is an R5 memory-management dependency.

## 11. Verification Examples

The following scenarios were exercised on the R4 build during integration testing.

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

**End of MPX R4 User Manual**
