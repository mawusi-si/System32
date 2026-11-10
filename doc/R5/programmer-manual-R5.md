# MPX R5 — Programmer's Manual

**System32 — MPX Operating System**
**West Virginia University | CS 450: Operating Systems Structure**

**Module:** R5 — Memory Management
**Version:** R5 1.0 (Phase 2)
**Date:** November 10, 2026
**Release:** Integrated memory manager — final R5 build

**Team:** System32 — Finan, Jake, Tyler, Mawusi
**Prepared for:** CS 450 Module R5 assessment

*Cumulative programmer reference: R1–R4 architecture, R5 Phase 1 heap algorithms and test evidence, and completed R5 Phase 2 integration, regression tests, and limitations. The `R5-Part1` tag preserves the standalone earlier state.*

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
- [15. R5 Phase 2 — Kernel Integration and Verification](#15-r5-phase-2--kernel-integration-and-verification)
  - [15.1 Registration and boot order](#151-registration-and-boot-order)
  - [15.2 Library memory API](#152-library-memory-api)
  - [15.3 Command-handler transition](#153-command-handler-transition)
  - [15.4 Process allocation, free, and coalescing](#154-process-allocation-free-and-coalescing)
  - [15.5 Integrated regression-test record](#155-integrated-regression-test-record)
  - [15.6 Known limitations and follow-on testing](#156-known-limitations-and-follow-on-testing)
- [16. Team Contributions — R5 Phases 1 and 2](#16-team-contributions--r5-phases-1-and-2)

<div style="break-after: page; page-break-after: always;"></div>

## 1. Purpose and Scope

Module R5 completes the existing MPX operating system through an integrated dynamic memory manager; it does not replace the earlier modules. This is a **cumulative technical manual**, retaining the R1 serial input/output and RTC pathways, R2 PCB structures and queues, R3 context switching, R4 scheduled command handler/idle/alarm processes, and the R5 heap manager used by their allocation and free paths.

R4 converted the command handler into a schedulable system process instead of a direct call from `kmain()`, added a priority-9 idle process, and created independent alarm processes. Context switches remain cooperative: `IDLE` yields and `EXIT` terminates a process. The R5 addition maintains address-ordered free and allocated Memory Control Block lists, first-fit splitting, deallocation, and adjacent-block coalescing.

Two test checkpoints are preserved: **Phase 1** initializes the standalone 50,000-byte heap and exposes four user-facing memory commands; **Phase 2** registers those functions with the system memory API before PCB creation, removes the direct Allocate/Free command interface, and keeps the two read-only display commands. Both phases were exercised on November 10, 2026, and the Phase 1 source state is preserved by the `R5-Part1` Git tag.

**Section guide:** Sections 2–13 document the inherited architecture and its source-level mechanisms; Section 14 retains original Phase 1 algorithm/test history; Section 15 describes the verified Phase 2 implementation and integrated runtime results; Section 16 records responsibility at the feature level. Historical R4 limitations are distinguished from the present Phase 2 behavior rather than silently discarded.

## 2. Source File Map
| File | Responsibility |
| --- | --- |
| `kernel/kmain.c` | Initializes core facilities and the R5 heap, registers allocation/free callbacks, creates `comhand` and `idle`, and starts dispatcher interrupt `0x60`. |
| `user/command_handler.c` | Command loop, automatic yield, alarm command, PCB management/display, and shutdown. |
| `user/core.c` | Provides `sys_idle_process()` and the five R3 demonstration processes. |
| `include/alarm.h` | Declares the alarm creation API. |
| `user/alarm.c` | Parses alarms, allocates/initializes PCBs and contexts, checks RTC, prints messages, and exits. |
| `include/mpx/pcb.h` | PCB and saved CPU-context definitions. |
| `kernel/pcb.c` | PCB creation/validation, process queues, and PCB/stack deallocation through `sys_free_mem()`. |
| `kernel/sys_call.c` | Cooperative `IDLE`/`EXIT` dispatch operations inherited from R3. |
| `kernel/sys_call_isr.s` | Assembly system-call/context-switch entry path. |
| `kernel/rtc.c` | RTC time source used by alarms. |
| `make/user.mk` | Includes alarm compilation in the build. |
| `include/mpx/heap.h` | Declares MCB structure and heap manager interfaces added in R5. |
| `kernel/heap.c` | Implements free/allocated lists, first-fit allocation, block splitting, freeing, and coalescing. |
| `make/kernel.mk` | Includes the R5 heap implementation in the kernel build. |
| `include/memory.h` | Declares `sys_set_heap_functions()`, `sys_alloc_mem()`, and `sys_free_mem()`. |
| `lib/core.c` | Owns allocator function pointers, selection of registered allocation/free routines, and a pre-registration fallback. **Left unchanged** in Phase 2. |

The exact interrupt-handler register push/pop sequence was inherited from the R3 implementation and was not newly audited for R5; repeated context switching and process exits were observed in the integrated Phase 2 build.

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
`kmain()` initializes serial I/O on `COM1`, GDT, IDT, interrupt request handlers, PIC, and virtual memory. In the current Phase 2 source, after those core facilities are ready and **before any MPX system PCB is created**, it initializes and registers the R5 heap:

```c
initialize_heap(50000);
sys_set_heap_functions(allocate_memory, free_memory);
```

It then creates the two R4 system processes and enters the dispatcher. **Historical difference:** the `R5-Part1` tag contains `initialize_heap(50000)` but does not register the allocator yet; its direct user commands were used for standalone testing.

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

The command loop handles process management, alarm creation, RTC operations, help/version, shutdown, and the **two retained R5 heap-list display commands**. Phase 1 included four heap commands, but the current Phase 2 command handler removes the direct Allocate/Free command handlers and their Help/dispatch entries. The `yield` command remains absent, consistent with R4 automatic yielding.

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

After the historical R4 alarms completed, neither PCB remained in the Ready queue; that historical test established logical removal but **not** memory reclamation. In the R5 Phase 2 integrated QEMU run, two new alarms also completed, and the final free-heap value returned to its post-boot level after all user processes exited (Section 15).

## 8. Cooperative Dispatcher and Context Handling
### 8.1 Key state in `kernel/sys_call.c`
`current_process` points to the PCB currently dispatched, while `original_context` preserves a context for returning when no process remains to dispatch. `next_ready()` reads the Ready queue head and removes it before dispatch. `dispatch(next)` marks the selected PCB `RUNNING`, records it as current, and returns the pointer to its saved CPU context.

### 8.2 `IDLE` operation
For `IDLE`, the dispatcher selects the next Ready PCB. If one exists and another PCB was running, it saves the previous process's current stack/context pointer, marks it Ready again, and re-inserts it. It then restores the selected PCB's saved context. If no Ready PCB exists, the current execution context is retained.

This mechanism explains why successive `show all` commands advanced `proc1`–`proc5` and eventually allowed both alarm processes to execute.

### 8.3 `EXIT` operation
For `EXIT`, the dispatcher attempts `pcb_free(current_process)`, clears its current pointer, and chooses the next Ready PCB. If none exists, it returns the saved original context. The original R4 build had no registered heap-free callback; in R5 Phase 2, `sys_free_mem()` is connected to `free_memory()`, and completed-process reclamation was observed through heap-list snapshots.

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
On confirmation, `cmd_shutdown()` calls `clear_queue()` for Ready, Blocked, Suspended Ready, and Suspended Blocked queues. That helper removes each PCB from its queue and calls `pcb_free(p)`. Errors removing a PCB abort the shutdown path. The historical code does not act on every `pcb_free()` return value inside `clear_queue()`; the **current registered free routine** is nevertheless active for the PCB and stack cleanup paths. Shutdown behavior was re-verified in Phase 2.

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

In the original R4 implementation, `sys_free_mem()` lacked a registered deallocator and returned `-1`, so removing a PCB from a scheduling queue did not establish that its memory was actually released. **R5 Phase 2 addresses this specific limitation** by registering `free_memory()` before any system PCB is created. Its runtime test demonstrated that deleting `proc1` returned both its 48-byte PCB and 1,024-byte stack, and a subsequent reload reused the same addresses. After other R3 processes and two alarms exited, the free list returned to its initial post-boot state. These observations establish the tested use cases, not a full memory-leak audit or long-running stress guarantee.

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
| Actual PCB/stack memory reclamation | `pcb_free()` source review | **Unavailable in original R4 baseline; verified for tested R5 Phase 2 cases in Section 15** |

## 13. Maintenance Notes and Extension Points
R5 Phase 2 has registered the tested allocator, removed the Phase 1 mutation commands, and demonstrated PCB/stack allocation, cleanup, coalescing, and reuse in QEMU. Future maintenance should test memory exhaustion during PCB creation, longer repeated allocation/exit sequences, and free-list invariants under varied ordering. If alarms must be scheduled across midnight, track dates or implement an explicit next-day policy rather than comparing only seconds since midnight. Continue testing protected system processes and R3/R4 scheduling after any PCB, interrupt, or heap changes.

The R5 submission requires two separate tagged releases. The R5 User Manual and Programmer's Manual PDFs belong in `documents/`; editable Markdown and contributions are maintained in `doc/R5/`.

## 14. R5 Heap Manager — Phase 1

### 14.1 Implementation files and data structures

`include/mpx/heap.h` declares `struct mcb` with `start` (first usable byte), `size` (usable bytes excluding the header), `next`, and `prev`. `kernel/heap.c` maintains separate address-ordered, doubly linked free and allocated lists. `mcb_insert()` inserts into address order, and `mcb_remove()` unlinks a block without returning its backing storage. The `mcb_free_head()` and `mcb_allocated_head()` accessors support read-only list traversal by the display commands.

### 14.2 Heap initialization

`initialize_heap(size_t size)` resets both lists and calls `kmalloc(size + sizeof(struct mcb), 0, NULL)` to reserve the initial MCB and usable bytes. It sets `start` immediately after the MCB and inserts one block in the free list. `kernel/kmain.c` calls `initialize_heap(50000)` after virtual-memory initialization and before process setup. **At the historical Phase 1 checkpoint**, a fresh boot showed a single free block of 50,000 bytes and an empty allocated list; **in integrated Phase 2**, the `comhand` and `idle` allocations consume blocks before the user sees the first prompt.

### 14.3 Allocation and splitting

`allocate_memory(size_t)` rejects a zero-size request and protects against integer overflow during 8-byte rounding. It searches the free list in address order, selecting the first block large enough for the rounded request (first-fit). When remaining space exceeds one MCB header, the block is split: an MCB is written after the allocated payload, and the remainder is inserted into the free list. Otherwise the full free block is consumed. The allocated block is added to the allocated list. The function returns the usable start address, or `NULL` on failure.

A block contains its MCB header immediately before its usable payload. For the observed 32-bit MPX layout, a header occupies 16 bytes (four 4-byte fields). For instance, after allocating 100 bytes, the block uses 104 aligned payload bytes and the next header begins 104 bytes after that usable start address. The first returned address `0x0D000010` and next `0x0D000088` differ by 120 bytes (104-byte allocation + 16-byte header).

### 14.4 Deallocation and coalescing

`free_memory(void *)` rejects `NULL` and searches the allocated list for an exact usable start address, avoiding dereferencing an arbitrary supplied address. It removes the matching block from the allocated list, inserts it into the free list, then merges physically adjacent free blocks with the preceding and following free neighbors. A successful operation returns `0`; an invalid address or double-free returns a nonzero error.

### 14.5 Phase 1 user-level test commands

| Command | Purpose | Phase 2 status |
|---|---|---|
| `allocate memory <size>` | Call `allocate_memory()` and print the usable address in hexadecimal | **Removed** from Phase 2 |
| `free memory <hex-address>` | Call `free_memory()` on the specified block | **Removed** from Phase 2 |
| `show allocated memory` | Display each allocated usable address (hex) and size (decimal) | **Retained** in Phase 2 |
| `show free memory` | Display each free usable address (hex) and size (decimal) | **Retained** in Phase 2 |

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
- **Release separation:** The Phase 1 tag must remain an untouched standalone checkpoint. Phase 2 registers `sys_set_heap_functions()` immediately after heap initialization and before other MPX modules allocate memory; the observed `kmain.c` satisfies that ordering.

## 15. R5 Phase 2 — Kernel Integration and Verification

### 15.1 Registration and boot order

The completed `kernel/kmain.c` places the following calls immediately together after the low-level VM setup and before `create_system_process()`:

```c
initialize_heap(50000);
sys_set_heap_functions(allocate_memory, free_memory);
```

Heap initialization uses `kmalloc()` once to obtain the raw backing reservation and constructs the initial MCB. Callback registration must occur **before** `pcb_setup()` allocates the `comhand` and `idle` PCBs/stacks. Otherwise, allocations performed through the old fallback could later be presented to the new `free_memory()` implementation even though those addresses are not tracked in the student-managed allocated list.

The remaining startup logic is retained: create `comhand` (system class, priority 0) and `idle` (system class, priority 9), prepare their initial saved contexts, and enter the cooperative dispatcher via software interrupt `0x60` with the `IDLE` operation. No replacement of the R3/R4 scheduler was required.

### 15.2 Library memory API

The existing registration API in `include/memory.h` is:

```c
void sys_set_heap_functions(
    void *(*alloc_fn)(size_t),
    int (*free_fn)(void *));
```

`lib/core.c` maintains two function pointers and implements the routing:

```c
void *sys_alloc_mem(size_t size)
{
    return malloc_function ? malloc_function(size)
                           : kmalloc(size, 0, NULL);
}

int sys_free_mem(void *ptr)
{
    return free_function ? free_function(ptr) : -1;
}
```

When `sys_set_heap_functions(allocate_memory, free_memory)` is called, subsequent `sys_alloc_mem()` requests go to first-fit `allocate_memory()`, and `sys_free_mem()` invokes `free_memory()`. This allows the existing `kernel/pcb.c` allocation and freeing paths to use the R5 heap without modifying `lib/core.c` or rewriting the dispatcher.

### 15.3 Command-handler transition

The direct memory-mutation commands were **Phase 1-only testing tools**. Phase 2 removes `cmd_allocate_memory()`, `cmd_free_memory()`, the now-unused `parse_memory_size()` helper, their dispatch branches, and their Help entries. It preserves:

- `cmd_show_allocated()` -> `mcb_allocated_head()` and `show_mcb()`;
- `cmd_show_free()` -> `mcb_free_head()` and `show_mcb()`;
- `print_hex()` for usable block addresses; and
- the inherited R1–R4 commands (process management, alarms, RTC, help, version, shutdown).

The integrated QEMU run confirmed that `allocate memory 100` and `free memory 0x12345678` are no longer recognized, while both Show Memory commands still display blocks. The kernel reports `MPX R5 1.0` at boot.

### 15.4 Process allocation, free, and coalescing

The first integrated heap snapshot, taken after boot, showed **four allocations**: 48-byte PCB, 1,024-byte stack, 48-byte PCB, and 1,024-byte stack, corresponding to the two R4 system processes.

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

Five suspended R3 processes were created through `loadr3 suspended`; the free list decreased to 42,272 bytes as ten additional PCB/stack blocks were allocated. Their process metadata and stacks were visible in the allocated list.

Deleting `proc1` freed the original 48-byte block at `0x0D0008B0` and its 1,024-byte stack at `0x0D0008F0`. The reclaimed contiguous region became **one free block of 1,088 bytes** at `0x0D0008B0`; that figure includes the 16-byte header eliminated when the two freed blocks were coalesced. Reloading `proc1` allocated at **the same two addresses**. This directly exercised free-list insertion, adjacent-block coalescing, and first-fit reuse through the existing PCB lifecycle.

After the resumed R3 processes and the two alarm processes finished, the free list returned to a **single 47,792-byte block at `0x0D0008B0`**, matching the post-boot state while the two system processes remained allocated. Thus the tested process/stack allocations were recovered; this is not a claim that an arbitrary stress workload was run.

### 15.5 Integrated regression-test record

The following observations came from the Phase 2 QEMU run on **November 10, 2026**:

| Feature / check | Observed evidence | Status |
|---|---|---|
| Compile, link, and boot | `make` produced `kernel.bin`; `./mpx.sh` started MPX | Passed |
| Version and Help | Displayed `MPX R5 1.0` and Phase 2 command list | Passed |
| Direct memory mutation interface removed | Both former Allocate/Free commands unrecognized | Passed |
| Heap-list display functions | Both Show Memory commands produced valid lists | Passed |
| Internal PCB/stack allocations | Four initial system blocks, followed by ten R3 blocks | Passed |
| Allocation/free/coalescing/reuse | Deleted then reloaded `proc1` at same addresses | Passed |
| Suspended process management | `loadr3 suspended` loaded five; `resume all` resumed four remaining | Passed |
| Cooperative dispatcher | `proc1`–`proc5` executed across command prompts and exited | Passed |
| RTC | `get time` and `get date` returned observed time/date | Passed |
| Two independent R4 alarms | `alarm000` and `alarm001` printed separate full messages | Passed |
| System-process protection | Block, suspend, delete, priority change rejected for `idle` | Passed |
| Memory restoration after process exits | One 47,792-byte free block (post-boot amount) | Passed |
| Clean confirmed shutdown | `yes` caused final shutdown/halt logs and returned to host terminal | Passed |

The two alarm events were observed at **19:53:40**, with messages `R5 first alarm test` and `R5 second alarm test`. Both alarm PCBs were later absent from the queue display. The final heap-restoration snapshot supports their cleanup alongside the other processes.

### 15.6 Known limitations and follow-on testing

- **Cooperative, not preemptive scheduling:** the command handler and other processes must yield or exit to allow subsequent dispatch.
- **Time-of-day alarms:** targets that are already earlier than the RTC's current time are immediately due; no next-day recurrence or midnight rollover policy is implemented.
- **First-fit behavior:** the verified sequence shows correct reuse and merging, but not exhaustive fragmentation or adversarial allocation patterns.
- **Memory exhaustion and failure paths:** a large-volume process creation/exit stress test and arbitrary corrupt-pointer scenarios were not performed.
- **Source portability:** the existing heap insertion's relational ordering of generic pointers is toolchain-dependent; when porting beyond the project's 32-bit environment, use explicit integer-address or typed byte-pointer comparisons as appropriate.

Keep the `R5-Part1` and `R5-Part2` tags separate; PDFs of the cumulative User and Programmer manuals and contributions belong in the repository `documents/` directory, with editable Markdown in `doc/R5/`.

## 16. Team Contributions — R5 Phases 1 and 2

Detailed attribution is maintained in `doc/R5/contributions-R5.md`.

| Contributor | Work |
|---|---|
| Mawusi | MCB structure, heap initialization, free/allocated lists and display commands |
| Jake | First-fit allocation, alignment/splitting, Phase 1 Allocate command |
| Tyler | Free validation and adjacent-block merging, Phase 1 Free command |
| Finan | Phase 1 testing and documentation; Phase 2 allocator registration, direct-command cleanup, system regression testing, and release documentation |

The **`R5-Part1` tag** is already preserved. The final integrated **`R5-Part2` tag/release** is prepared only after the Phase 2 source and documentation are finalized.
