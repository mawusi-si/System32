# MPX R5 — Programmer's Manual

**System32 — MPX Operating System**  
**West Virginia University | CS 450: Operating Systems Structure**

**Module:** R5 — Memory Management  
**Version:** R5 1.0 (Phase 1)  
**Date:** November 10, 2026  
**Release:** Standalone memory manager, before Phase 2 integration

**Team:** System32 — Finan, Jake, Tyler, Mawusi  
**Prepared for:** CS 450 Module R5 assessment

*This version documents tested Phase 1 behavior. Phase 2 changes and regression tests are not yet verified.*

---

<div style="break-after: page; page-break-after: always;"></div>

## Table of Contents

- [1. Purpose and Scope](#1-purpose-and-scope)
- [2. Source File Map](#2-source-file-map)
- [3. Runtime Architecture](#3-runtime-architecture)
  - [3.1 Process classes and priorities](#31-process-classes-and-priorities)
  - [3.2 Four PCB queues](#32-four-pcb-queues)
  - [3.3 Cooperative scheduling model](#33-cooperative-scheduling-model)
- [4. Kernel Boot and System-Process Creation](#4-kernel-boot-and-system-process-creation)
  - [4.1 Initialization sequence](#41-initialization-sequence)
  - [4.2 `create_system_process()`](#42-create_system_process)
  - [4.3 Entering the dispatcher](#43-entering-the-dispatcher)
- [5. Command Handler as a Scheduled Process](#5-command-handler-as-a-scheduled-process)
  - [5.1 Automatic yielding](#51-automatic-yielding)
  - [5.2 Running-process display](#52-running-process-display)
  - [5.3 System-process protections](#53-system-process-protections)
- [6. Dedicated Idle Process](#6-dedicated-idle-process)
  - [6.1 Entry function](#61-entry-function)
  - [6.2 Why it matters](#62-why-it-matters)
- [7. Independent Alarm Subsystem](#7-independent-alarm-subsystem)
  - [7.1 Public API and command routing](#71-public-api-and-command-routing)
  - [7.2 `struct alarm_data`](#72-struct-alarm_data)
  - [7.3 Input parsing and validation](#73-input-parsing-and-validation)
  - [7.4 Unique PCB names](#74-unique-pcb-names)
  - [7.5 Alarm PCB and initial context](#75-alarm-pcb-and-initial-context)
  - [7.6 Alarm execution loop](#76-alarm-execution-loop)
  - [7.7 Concurrent alarm behavior](#77-concurrent-alarm-behavior)
- [8. Cooperative Dispatcher and Context Handling](#8-cooperative-dispatcher-and-context-handling)
  - [8.1 Key state in `kernel/sys_call.c`](#81-key-state-in-kernelsys_callc)
  - [8.2 `IDLE` operation](#82-idle-operation)
  - [8.3 `EXIT` operation](#83-exit-operation)
  - [8.4 ISR boundary](#84-isr-boundary)
- [9. Shutdown Implementation](#9-shutdown-implementation)
  - [9.1 Command confirmation](#91-command-confirmation)
  - [9.2 Removing queued PCBs](#92-removing-queued-pcbs)
  - [9.3 Exiting the command handler](#93-exiting-the-command-handler)
- [10. PCB Allocation and Historical R4 Limitation](#10-pcb-allocation-and-historical-r4-limitation)
  - [10.1 PCB creation](#101-pcb-creation)
  - [10.2 R4 `pcb_free()` memory-reclamation limitation](#102-r4-pcb_free-memory-reclamation-limitation)
  - [10.3 Additional scope boundaries](#103-additional-scope-boundaries)
- [11. Build, Test, and Reproduce](#11-build-test-and-reproduce)
  - [11.1 Build and boot](#111-build-and-boot)
  - [11.2 Dispatcher and queue checks](#112-dispatcher-and-queue-checks)
  - [11.3 Alarm checks](#113-alarm-checks)
  - [11.4 Queue transitions and protections](#114-queue-transitions-and-protections)
  - [11.5 Shutdown check](#115-shutdown-check)
- [12. Historical R4 Verification Summary](#12-historical-r4-verification-summary)
- [13. Maintenance Notes and Extension Points](#13-maintenance-notes-and-extension-points)
- [14. R5 Heap Manager — Phase 1](#14-r5-heap-manager--phase-1)
  - [14.1 Implementation files and data structures](#141-implementation-files-and-data-structures)
  - [14.2 Heap initialization](#142-heap-initialization)
  - [14.3 Allocation and splitting](#143-allocation-and-splitting)
  - [14.4 Deallocation and coalescing](#144-deallocation-and-coalescing)
  - [14.5 Phase 1 user-level test commands](#145-phase-1-user-level-test-commands)
  - [14.6 Observed Phase 1 test results — November 10, 2026](#146-observed-phase-1-test-results--november-10-2026)
  - [14.7 Implementation checks and remaining risks](#147-implementation-checks-and-remaining-risks)
- [15. Phase 2 Integration Plan (Not Yet Tested)](#15-phase-2-integration-plan-not-yet-tested)
- [16. Team Contributions — R5 Phase 1](#16-team-contributions--r5-phase-1)

<div style="break-after: page; page-break-after: always;"></div>

## 1. Purpose and Scope
Module R5 adds a standalone dynamic heap manager to the existing MPX operating system. The previous R4 release applied the cooperative dispatcher introduced in R3 to the command handler itself. The command handler is now a scheduled system process rather than a direct function call from `kmain()`. R4 also adds a lowest-priority idle process and user-created, independent alarm processes. R1 serial I/O and RTC features, R2 PCB queues, and R3 context switching remain in use.

The R4 handout calls for (1) two system processes created by `kmain()`, (2) an automatically yielding command handler, (3) removal of the user-facing `yield` command, (4) shutdown via `sys_req(EXIT)`, and (5) alarms that run as separate ready, non-suspended processes, remain idle until due, then print and exit. Multiple alarm PCBs may share the same alarm entry function.

Sections 3–13 preserve the earlier R4 architecture and historical test findings. Section 14 documents the R5 Phase 1 source implementation and the runtime tests completed November 10, 2026. Phase 2 kernel integration and R1–R4 regression tests have not yet been completed; see Section 15.

## 2. Source File Map
| File | Responsibility |
| --- | --- |
| `kernel/kmain.c` | Initializes MPX, creates `comhand` and `idle`, and starts dispatcher interrupt `0x60`. |
| `user/command_handler.c` | Command loop, automatic yield, alarm command, PCB management/display, and shutdown. |
| `user/core.c` | Provides `sys_idle_process()` and the five R3 demonstration processes. |
| `include/alarm.h` | Declares the alarm creation API. |
| `user/alarm.c` | Parses alarms, allocates/initializes PCBs and contexts, checks RTC, prints messages, and exits. |
| `include/mpx/pcb.h` | PCB and saved CPU-context definitions. |
| `kernel/pcb.c` | PCB creation, validation, queue operations, and cleanup attempts. |
| `kernel/sys_call.c` | Cooperative `IDLE`/`EXIT` dispatch operations inherited from R3. |
| `kernel/sys_call_isr.s` | Assembly system-call/context-switch entry path. |
| `kernel/rtc.c` | RTC time source used by alarms. |
| `make/user.mk` | Includes alarm compilation in the build. |
| `include/mpx/heap.h` | Declares MCB structure and heap manager interfaces added in R5. |
| `kernel/heap.c` | Implements free/allocated lists, first-fit allocation, block splitting, freeing, and coalescing. |
| `make/kernel.mk` | Includes the R5 heap implementation in the kernel build. |

The exact interrupt-handler instructions were not re-inspected during this R4 review; its dispatch role is established by the R3 design and observed R4 execution.

## 3. Runtime Architecture
### 3.1 Process classes and priorities
MPX uses `SYSTEM_PROCESS` and `USER_PROCESS`. A lower numerical priority has higher scheduling precedence. PCB validation accepts priorities from **0 through 9**. R4 creates `comhand` as a system process at priority **0**, `idle` as a system process at priority **9**, and each alarm as a user process at priority **1**. The observed R3 demonstration processes also run at priority **1**.

| Process | Class | Priority | Entry point |
| --- | --- | --- | --- |
| `comhand` | System | 0 | `command_handler()` |
| `idle` | System | 9 | `sys_idle_process()` |
| `alarm000`, `alarm001`, … | User | 1 | `alarm_process(data)` |
| `proc1`–`proc5` | User | 1 | Corresponding R3 test function |

`RUNNING` processes are not stored in the Ready queue. The user-facing `show all` command prints the current running PCB separately, then prints the four real queues.

### 3.2 Four PCB queues
`kernel/pcb.c` maintains distinct queues for **Ready**, **Blocked**, **Suspended Ready**, and **Suspended Blocked** processes. Suspension is a separate attribute from the Ready/Blocked state. Ready, non-suspended PCBs are eligible for dispatch. `pcb_find()` searches all four queue heads; `pcb_insert()` selects a destination queue based on state and suspended status.

### 3.3 Cooperative scheduling model
A running process voluntarily calls `sys_req(IDLE)` to give the dispatcher an opportunity to select another Ready process. An ending process calls `sys_req(EXIT)` so the dispatcher can select a successor. R4 does **not** demonstrate a preemptive time-slice scheduler. Processes of equal priority were observed rotating through the Ready queue when they yielded.

## 4. Kernel Boot and System-Process Creation
### 4.1 Initialization sequence
`kmain()` initializes serial I/O on `COM1`, GDT, IDT, interrupt request handlers, PIC, and virtual memory. After those kernel facilities are ready, Phase 1 calls `initialize_heap(50000)` in the MPX module-initialization section. It then creates the two R4 system processes and enters the dispatcher. The Phase 2 allocator hook is not yet enabled.

### 4.2 `create_system_process()`
The helper in `kernel/kmain.c` accepts the process name, C entry function, and priority. It calls `pcb_setup(name, SYSTEM_PROCESS, priority)`, initializes the saved context within the PCB's stack, marks the PCB Ready and not suspended, and calls `pcb_insert(p)`.

Its context initialization sets `cs = 0x08`, data/stack selectors to `0x10`, an initial stack pointer, `eip` to the supplied entry function, and `eflags = 0x0202`. This prepares the PCB to be dispatched as a runnable process.

```text
create_system_process("comhand", command_handler, 0);
create_system_process("idle", sys_idle_process, 9);
```

Creation failures are checked: if either helper call fails, `kmain()` logs the error and returns rather than entering the dispatcher.

### 4.3 Entering the dispatcher
After creating both PCBs, `kmain()` starts process scheduling with an x86 software interrupt:

```text
__asm__ volatile ("int $0x60" :: "a"(IDLE) : "memory");
```

This invokes the system-call path with the `IDLE` operation. Unlike R3, `kmain()` does not call `command_handler()` directly. Successful shutdown eventually returns control from the dispatcher toward the remaining `kmain()` shutdown messages and CPU halt.

## 5. Command Handler as a Scheduled Process
### 5.1 Automatic yielding
`user/command_handler.c` defines `void command_handler(void)`. Inside the infinite command loop, it calls `sys_req(IDLE)` **before** printing `MPX>` and reading the next command through serial I/O. This is R4's automatic cooperative multitasking: users need not manually type a `yield` command.

```text
for (;;) {
    const char *args;
    sys_req(IDLE);
    print("\r\nMPX> ");
    if (sys_req(READ, COM1, line, sizeof(line)) < 0) {
        continue;
    }
    /* command dispatch follows */
}
```

The command loop handles process commands, alarm creation, RTC operations, help/version, shutdown, and four R5 Phase 1 memory commands. The `yield` command was removed from the displayed R4 command list, consistent with the assignment.

### 5.2 Running-process display
`show all` prints a `RUNNING PROCESS` section using `current_process`, followed by Ready, Blocked, Suspended Ready, and Suspended Blocked queue headings. The `show_queue()` helper prints **No processes.** for an empty queue. This prevents the running PCB from being incorrectly presented as a fifth PCB queue.

### 5.3 System-process protections
R4 testing confirmed that commands attempting to block, suspend, delete, or change the priority of `idle` are rejected with a system-process protection message. This helps protect the scheduler's fallback process. Equivalent commands targeting other system processes should remain governed by the PCB command checks; the reviewed tests specifically exercised `idle`.

## 6. Dedicated Idle Process
### 6.1 Entry function
`sys_idle_process()` is defined in `user/core.c` and used by `kmain()`:

```text
void sys_idle_process(void)
{
    char msg[] = "IDLE PROCESS EXECUTING.\r\n";
    for (;;) {
        sys_req(WRITE, COM1, msg, strlen(msg));
        sys_req(IDLE);
    }
}
```

The function loops indefinitely, printing a diagnostic message and voluntarily yielding. With priority 9, it acts as the lowest-priority runnable system process. The output `IDLE PROCESS EXECUTING.` was observed between command interactions when no other higher-priority process was dispatched in that step.

### 6.2 Why it matters
A dedicated idle PCB allows the dispatcher to keep scheduling an actual process even when application test processes are absent. It also exercises the R3 save/restore path through ordinary R4 scheduling, rather than leaving an unscheduled command loop executing directly from the kernel.

## 7. Independent Alarm Subsystem
### 7.1 Public API and command routing
`include/alarm.h` declares:

```text
int alarm_create(const char *args);
```

The command handler recognizes an `alarm` command and passes its arguments to `alarm_create(args)`. The accepted syntax is `alarm hh:mm:ss <message>` using 24-hour time.

### 7.2 `struct alarm_data`
`user/alarm.c` defines the per-alarm data:

```text
#define ALARM_MESSAGE_SIZE 100
#define ALARM_PRIORITY 1
struct alarm_data {
    int target_seconds;
    char message[ALARM_MESSAGE_SIZE];
};
```

The requested time is stored as seconds since midnight; messages are copied into a fixed-size 100-byte array, allowing **1–99 message characters** plus the terminating null byte. Each alarm has its own `alarm_data` on its own PCB stack; this prevents one alarm message from overwriting another.

### 7.3 Input parsing and validation
`alarm_create()` checks the input length, literal colon positions in `hh:mm:ss`, digit positions, the separator space, and the time bounds (**hours 00–23; minutes and seconds 00–59**). It skips leading spaces in the message, rejects empty messages, and rejects messages of length 100 or more. On invalid input it prints an explanatory error and returns `-1`; success returns `0`.

The implementation treats the requested time as a time **on the current day**, without waiting until tomorrow if that clock time has already passed.

### 7.4 Unique PCB names
`alarm_create()` searches for an available name using the fixed eight-character pattern `alarm000` through `alarm999`, checking `pcb_find(name)` before selecting a name. The first two alarms in the test log were created as `alarm000` and `alarm001`.

### 7.5 Alarm PCB and initial context
Each alarm is created through:

```text
p = pcb_setup(name, USER_PROCESS, ALARM_PRIORITY);
```

Its `alarm_data` is placed near the high end of the process stack. The code then constructs a C-style initial call frame containing an argument pointer, allocates an initial `struct context` lower on that stack, zeroes it, initializes segment registers, `esp`, `ebp`, `eip = alarm_process`, and `eflags = 0x202`, and saves the context location in `p->stack_pointer`. Finally it sets `READY`, sets `NOT_SUSPENDED`, and calls `pcb_insert(p)`.

This allows **multiple different PCBs to execute the same `alarm_process()` function**, with distinct per-process times and messages, as required by R4.

### 7.6 Alarm execution loop
`alarm_process(struct alarm_data *data)` repeatedly obtains `hours`, `minutes`, and `seconds` from `rtc_get_time()`, converts the current time to seconds since midnight, and compares it to `data->target_seconds`.

- **Before the target time:** calls `sys_req(IDLE)` and remains active for a later dispatch.

- **At or after the target time:** prints a timestamp and its own stored message, then calls `sys_req(EXIT)` to terminate.

The implementation tests `now >= target_seconds`, which permits alarms to fire **late but not early**. Because the time comparison is tied only to the current day's clock, an alarm scheduled for an earlier hour is immediately due when first dispatched.

The timestamp is printed using serial `sys_req(WRITE, COM1, ...)`. Each alarm PCB independently manages its own completion.

### 7.7 Concurrent alarm behavior
Observed test creation:

```text
MPX> alarm 00:00:00 First alarm test message
Created alarm000.
MPX> alarm 00:00:00 Second alarm test message
Created alarm001.
```

Both alarm PCBs appeared in the Ready queue together with R3 demonstration processes. Subsequent cooperative dispatches produced:

```text
Alarm at 18:03:35: First alarm test message
Alarm at 18:04:18: Second alarm test message
```

After the alarms completed, neither alarm PCB appeared in `show all`'s Ready queue. This validates independent scheduling, complete multiword messages, and logical PCB removal. It does **not** establish reclamation of allocated memory.

## 8. Cooperative Dispatcher and Context Handling
### 8.1 Key state in `kernel/sys_call.c`
`current_process` points to the PCB currently dispatched, while `original_context` preserves a context for returning when no process remains to dispatch. `next_ready()` reads the Ready queue head and removes it before dispatch. `dispatch(next)` marks the selected PCB `RUNNING`, records it as current, and returns the pointer to its saved CPU context.

### 8.2 `IDLE` operation
For `IDLE`, the dispatcher selects the next Ready PCB. If one exists and another PCB was running, it saves the previous process's current stack/context pointer, marks it Ready again, and re-inserts it. It then restores the selected PCB's saved context. If no Ready PCB exists, the current execution context is retained.

This mechanism explains why successive `show all` commands advanced `proc1`–`proc5` and eventually allowed both alarm processes to execute.

### 8.3 `EXIT` operation
For `EXIT`, the dispatcher attempts `pcb_free(current_process)`, clears its current pointer, and chooses the next Ready PCB. If none exists, it returns the saved original context. As detailed in Section 10, the historical R4 memory free path could not reclaim allocations without a registered heap allocator; this describes the R4 baseline, not verified R5 Phase 2 behavior.

### 8.4 ISR boundary
`kernel/sys_call_isr.s` is the assembly interrupt entry/return mechanism for the system-call path. The precise register push/pop sequence is inherited from R3 and was not separately audited in the supplied R4 source excerpts. The R4 runtime did demonstrate repeated context switching and returns.

## 9. Shutdown Implementation
### 9.1 Command confirmation
`cmd_shutdown()` first calls `sys_req(IDLE)`, then asks:

```text
Shut down MPX? Type "yes" to confirm:
```

It reads up to 16 bytes from serial input and accepts either `yes` or `y`. Other input prints `Shutdown cancelled.` and resumes the command loop. The message names `yes`, even though the implementation also accepts `y`.

### 9.2 Removing queued PCBs
On confirmation, `cmd_shutdown()` calls `clear_queue()` for Ready, Blocked, Suspended Ready, and Suspended Blocked queues. That helper removes each PCB from its queue and calls `pcb_free(p)`. Errors removing a PCB abort the shutdown path. The return value from `pcb_free(p)` is not acted on in `clear_queue()`, consistent with the absence of a working registered deallocator in the original R4 build.

### 9.3 Exiting the command handler
On successful confirmation and queue clearing, the command handler prints `Exiting command handler...`, then uses `sys_req(EXIT)` to terminate its own execution. The retained kernel path logs shutdown and halt messages.

A successful test produced:

```text
Shut down MPX? Type "yes" to confirm: yes
Exiting command handler...
klogv: Starting system shutdown procedure...
klogv: Halting CPU...
```

Control then returned to the macOS shell after QEMU stopped.

## 10. PCB Allocation and Historical R4 Limitation
### 10.1 PCB creation
`pcb_setup()` in `kernel/pcb.c` rejects null/empty names, overlong names, invalid classes, priorities outside 0–9, and duplicate names among queued PCBs. It then uses `pcb_allocate()`, copies the process name, sets class, priority, `READY` state, and `NOT_SUSPENDED` status.

### 10.2 R4 `pcb_free()` memory-reclamation limitation
The inspected `pcb_free()` checks for a null or still-queued PCB, then calls:

```text
stack_result = sys_free_mem(p->stack);
pcb_result = sys_free_mem(p);
```

In the original R4 implementation, source comments stated that `sys_free_mem()` lacked a backing allocator and returned `-1`. Thus an exiting or removed PCB can vanish from scheduling queues while the allocated PCB/stack memory remains unreclaimed. Do not claim R5 system-level reclamation is fixed before Phase 2 runtime testing. A larger-volume or long-running alarm stress test could be affected by this limitation; such a test was not performed.

### 10.3 Additional scope boundaries
- R4 alarms are compared against a 24-hour clock, not stored as dated future events; midnight rollover to the next day is not supported by the inspected comparison.

- Alarms cooperate through `IDLE`; their exact firing latency depends on when the dispatcher next runs them.

- The supplied R4 tests demonstrate normal startup, command interleaving, two simultaneous alarm PCBs, message delivery, queue removal, suspended loading/resumption, protection checks on `idle`, and clean shutdown. They do not constitute exhaustive stress testing or a memory-leak audit.

## 11. Build, Test, and Reproduce
### 11.1 Build and boot
From the repository root on the development Mac:

```text
make
./mpx.sh
```

Build failures must be corrected before boot. During R4 integration, a missing final newline in `user/alarm.c` was corrected to satisfy the `-Werror,-Wnewline-eof` compiler settings. The reviewed version compiled and booted successfully.

### 11.2 Dispatcher and queue checks
```text
show all
loadr3
show all
```

Verify `comhand` is the running system process, `idle` is Ready at priority 9, all four queue headings appear, and the five demonstration processes enter Ready and dispatch during later commands.

### 11.3 Alarm checks
```text
get time
alarm 00:00:00 First alarm test message
alarm 00:00:00 Second alarm test message
show all
```

In a test where the RTC is later than midnight, those alarms are due when dispatched. Continue issuing harmless commands if other Ready processes still need CPU time. Confirm both messages appear, and then confirm both alarm PCBs leave the queues.

### 11.4 Queue transitions and protections
After all prior `proc1`–`proc5` have exited, run:

```text
loadr3 suspended
show ready
resume all
show ready
block idle
suspend idle
delete idle
set priority idle 1
```

Verify suspended PCBs move to Ready upon resumption and the idle system process is protected from the specified modifications. If any `proc` names are still active, `loadr3 suspended` can partially load only names not already present; this was observed during testing and is not the same as a clean five-process suspended-load test.

### 11.5 Shutdown check
```text
shutdown
```

When prompted, type `yes` once and press Enter. Verify `Exiting command handler...`, kernel shutdown logs, and return to the host shell.

## 12. Historical R4 Verification Summary
| Behavior | Basis | Outcome |
| --- | --- | --- |
| Two system PCBs in `kmain()` | Reviewed source; startup log | Verified |
| `comhand` priority 0 / `idle` priority 9 | Reviewed source; `show all` | Verified |
| Automatic command-handler yielding | Reviewed source; process interleaving | Verified |
| Five R3 test processes dispatched | QEMU transcript | Verified |
| Four distinct PCB queue displays | Source grep; QEMU transcript | Verified |
| Two separate alarm processes | Source review; QEMU transcript | Verified |
| Complete multiword alarm messages | QEMU transcript | Verified |
| Alarm processes disappear from queues | QEMU transcript | Verified logically |
| Suspended PCB resumption | QEMU transcript | Verified for three PCBs |
| System-process protection | QEMU transcript | Verified for `idle` |
| Clean confirmed shutdown | QEMU transcript | Verified |
| Actual PCB/stack memory reclamation | `pcb_free()` source review | **Not implemented in R4 baseline; R5 Phase 2 not yet verified** |

## 13. Maintenance Notes and Extension Points
For R5, the remaining work is to register the tested allocator as the system heap manager, remove the Phase 1 allocate/free commands, and verify all paths that create and destroy PCBs and stacks. If alarm behavior is later required across midnight, track dates or implement an explicit next-day scheduling policy rather than relying only on seconds since midnight. Retain protection checks on system processes and rerun the R3 context-switching and R4 multi-alarm regression tests after dispatcher or PCB changes.

The R5 submission requires two separate tagged releases. The R5 User Manual and Programmer's Manual PDFs belong in `documents/`; editable Markdown and contributions are maintained in `doc/R5/`.

## 14. R5 Heap Manager — Phase 1

### 14.1 Implementation files and data structures

`include/mpx/heap.h` declares `struct mcb` with `start` (first usable byte), `size` (usable bytes excluding the header), `next`, and `prev`. `kernel/heap.c` maintains separate address-ordered, doubly linked free and allocated lists. `mcb_insert()` inserts into address order, and `mcb_remove()` unlinks a block without returning its backing storage. The `mcb_free_head()` and `mcb_allocated_head()` accessors support read-only list traversal by the display commands.

### 14.2 Heap initialization

`initialize_heap(size_t size)` resets both lists and calls `kmalloc(size + sizeof(struct mcb), 0, NULL)` to reserve the initial MCB and usable bytes. It sets `start` immediately after the MCB and inserts one block in the free list. `kernel/kmain.c` calls `initialize_heap(50000)` after virtual-memory initialization and before process setup. A successful fresh boot showed a single free block of 50,000 bytes and no allocated blocks.

### 14.3 Allocation and splitting

`allocate_memory(size_t)` rejects a zero-size request and protects against integer overflow during 8-byte rounding. It searches the free list in address order, selecting the first block large enough for the rounded request (first-fit). When remaining space exceeds one MCB header, the block is split: an MCB is written after the allocated payload, and the remainder is inserted into the free list. Otherwise the full free block is consumed. The allocated block is added to the allocated list. The function returns the usable start address, or `NULL` on failure.

A block contains its MCB header immediately before its usable payload. For the observed 32-bit MPX layout, a header occupies 16 bytes (four 4-byte fields). For instance, after allocating 100 bytes, the block uses 104 aligned payload bytes and the next header begins 104 bytes after that usable start address. The first returned address `0x0D000010` and next `0x0D000088` differ by 120 bytes (104-byte allocation + 16-byte header).

### 14.4 Deallocation and coalescing

`free_memory(void *)` rejects `NULL` and searches the allocated list for an exact usable start address, avoiding dereferencing an arbitrary supplied address. It removes the matching block from the allocated list, inserts it into the free list, then merges physically adjacent free blocks with the preceding and following free neighbors. A successful operation returns `0`; an invalid address or double-free returns a nonzero error.

### 14.5 Phase 1 user-level test commands

| Command | Purpose | Phase 2 status |
|---|---|---|
| `allocate memory <size>` | Call `allocate_memory()` and print the usable address in hexadecimal | Remove from command handler |
| `free memory <hex-address>` | Call `free_memory()` on the specified block | Remove from command handler |
| `show allocated memory` | Display each allocated usable address (hex) and size (decimal) | Retain |
| `show free memory` | Display each free usable address (hex) and size (decimal) | Retain |

The library routines do not print unspecified user I/O; the command handler owns user-facing messages.

### 14.6 Observed Phase 1 test results — November 10, 2026

| Test | Observed result |
|---|---|
| Build and boot | `make clean` and `make` succeeded; MPX booted using `./mpx.sh` |
| Initial heap | One free block at `0x0D000010`, size 50,000; allocated list empty |
| Allocate 100, 200, 300 | Addresses `0x0D000010`, `0x0D000088`, `0x0D000160`; rounded sizes 104, 200, 304 |
| Remaining free block | Address `0x0D0002A0`, size 49,344 |
| Invalid allocations | Zero-byte and 60,000-byte requests rejected |
| Free middle block | A 200-byte free block appeared while other allocations remained intact |
| Free remaining blocks | Adjacent blocks coalesced into one 50,000-byte free block |
| Invalid/double free | Both were rejected without observed crash |
| Heap reuse | A subsequent allocation of 50,000 bytes succeeded; free list became empty |

These tests support the tested Phase 1 cases. They do not establish exhaustive correctness or system-level allocation behavior.

### 14.7 Implementation checks and remaining risks

- **Free-list invariants:** Each MCB belongs to exactly one list; list links, head/tail pointers, and address ordering must remain consistent after every split or merge.
- **Pointer arithmetic:** MCB adjacency checks use byte pointers (`char *`) and must compare addresses at block boundaries. The current sorted insertion uses relational comparison on `void *` pointers; while compiled by the project's toolchain, this is not a portable C pattern and merits review if the implementation changes.
- **Error handling:** The observed tests covered zero-byte/oversized allocation, invalid free addresses, and double-free. They do **not** cover random operation sequences, simultaneous kernel allocation paths, or exhaustive memory corruption detection.
- **Integration hazard:** Do not activate `sys_set_heap_functions()` before tagging Part 1; in Part 2 it must be registered immediately after heap initialization and before other MPX modules that allocate memory.

## 15. Phase 2 Integration Plan (Not Yet Tested)

After preserving the Phase 1 Git tag, add the following **in `kernel/kmain.c`**, before initializing any other MPX modules that allocate memory:

```c
initialize_heap(50000);
sys_set_heap_functions(allocate_memory, free_memory);
```

Remove the user-facing `allocate memory` and `free memory` command handlers and their Help entries, but keep `show allocated memory` and `show free memory` so the instructor can inspect active heap state. Build and boot, then rerun the R1–R4 command, PCB, scheduling, alarm, and shutdown regression tests. Check allocator behavior while processes/alarms are created and removed. Record actual results before describing Phase 2 as complete.

**Status at document revision:** Phase 1 tested; Phase 2 integration, regression testing, and second release not yet verified.

## 16. Team Contributions — R5 Phase 1

The full individual contributions record is maintained in `doc/R5/contributions-R5.md`.

| Contributor | Work represented in Phase 1 |
|---|---|
| Mawusi | Heap/MCB initialization, memory lists and helpers, `show free memory` and `show allocated memory` commands |
| Jake | First-fit allocation, block splitting, allocate command, invalid-request handling |
| Tyler | Deallocation, adjacent-block merging, free command, invalid-address and double-free handling |
| Finan | Reviewed teammates' code, ran QEMU allocation/free/error tests, updated version/help text, organized and revised R5 documentation |

**Phase 2 integration and regression testing have not yet been credited as completed work.** Update this section and the contributions file after those tasks are performed and verified.
