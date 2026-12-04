# MPX R6 — Programmer's Manual

**System32 — MPX Operating System**  
**West Virginia University | CS 450: Operating Systems Structure**

**Module:** R6 — Interrupt-Driven I/O and Final System Integration  
**Version:** R6 1.0  
**Date:** December 3, 2026  
**Release:** Final R6 implementation

**Team:** System32 — Finan, Jake, Tyler, Mawusi  
**Prepared for:** CS 450 Module R6 assessment

*Final cumulative technical reference covering kernel architecture, process scheduling, integrated memory management, interrupt-driven serial I/O, device request scheduling, and verified system integration.*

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
  - [4.4 The R6 idle process](#44-the-r6-idle-process)
- [5. Process Control Blocks and Lifecycle](#5-process-control-blocks-and-lifecycle)
  - [5.1 PCB creation and validation](#51-pcb-creation-and-validation)
  - [5.2 Queue and state transitions](#52-queue-and-state-transitions)
  - [5.3 PCB release and ownership](#53-pcb-release-and-ownership)
  - [5.4 System-process protections](#54-system-process-protections)
- [6. System Calls and Context Switching](#6-system-calls-and-context-switching)
  - [6.1 User-to-kernel interface](#61-user-to-kernel-interface)
  - [6.2 Dispatcher state](#62-dispatcher-state)
  - [6.3 `IDLE` operation](#63-idle-operation)
  - [6.4 `EXIT` operation](#64-exit-operation)
  - [6.5 Assembly boundary](#65-assembly-boundary)
- [7. Integrated Dynamic Memory Management](#7-integrated-dynamic-memory-management)
  - [7.1 Memory Control Block structure and lists](#71-memory-control-block-structure-and-lists)
  - [7.2 Heap initialization and registration](#72-heap-initialization-and-registration)
  - [7.3 Allocation and splitting](#73-allocation-and-splitting)
  - [7.4 Deallocation and coalescing](#74-deallocation-and-coalescing)
  - [7.5 Library memory interface](#75-library-memory-interface)
  - [7.6 Heap displays and observed R6 layout](#76-heap-displays-and-observed-r6-layout)
  - [7.7 Allocator invariants](#77-allocator-invariants)
- [8. Serial Device Driver Architecture](#8-serial-device-driver-architecture)
  - [8.1 UART and device mapping](#81-uart-and-device-mapping)
  - [8.2 Device Control Block](#82-device-control-block)
  - [8.3 I/O Control Block](#83-io-control-block)
  - [8.4 Opening and closing a device](#84-opening-and-closing-a-device)
  - [8.5 Driver return values](#85-driver-return-values)
- [9. Interrupt-Driven Input and Output](#9-interrupt-driven-input-and-output)
  - [9.1 Read request initialization](#91-read-request-initialization)
  - [9.2 Read-ahead ring buffer](#92-read-ahead-ring-buffer)
  - [9.3 Input interrupt and line editing](#93-input-interrupt-and-line-editing)
  - [9.4 Write request initialization](#94-write-request-initialization)
  - [9.5 Transmit interrupt and completion](#95-transmit-interrupt-and-completion)
  - [9.6 First-level interrupt dispatch](#96-first-level-interrupt-dispatch)
- [10. I/O Scheduling and Completion](#10-io-scheduling-and-completion)
  - [10.1 Request submission](#101-request-submission)
  - [10.2 Completion processing](#102-completion-processing)
  - [10.3 Why independent direction queues are used](#103-why-independent-direction-queues-are-used)
  - [10.4 Request ownership and synchronization](#104-request-ownership-and-synchronization)
- [11. Command Handler and Terminal Integration](#11-command-handler-and-terminal-integration)
  - [11.1 Command loop](#111-command-loop)
  - [11.2 Command groups and interface changes](#112-command-groups-and-interface-changes)
  - [11.3 Queue displays and output grouping](#113-queue-displays-and-output-grouping)
  - [11.4 Deleting blocked processes](#114-deleting-blocked-processes)
- [12. Independent Alarm Subsystem](#12-independent-alarm-subsystem)
  - [12.1 Public API and command routing](#121-public-api-and-command-routing)
  - [12.2 Per-process data](#122-per-process-data)
  - [12.3 Parsing and validation](#123-parsing-and-validation)
  - [12.4 Unique PCB names and initial context](#124-unique-pcb-names-and-initial-context)
  - [12.5 Execution loop and R6 output](#125-execution-loop-and-r6-output)
  - [12.6 Verification and maintenance](#126-verification-and-maintenance)
- [13. Shutdown and Resource Cleanup](#13-shutdown-and-resource-cleanup)
  - [13.1 Confirmation](#131-confirmation)
  - [13.2 Device and PCB cleanup](#132-device-and-pcb-cleanup)
  - [13.3 Final context and halt](#133-final-context-and-halt)
- [14. Build, Run and Debug](#14-build-run-and-debug)
  - [14.1 Build environment](#141-build-environment)
  - [14.2 Debugger connection](#142-debugger-connection)
  - [14.3 Automated function-entry verification](#143-automated-function-entry-verification)
  - [14.4 Inspecting a stalled request](#144-inspecting-a-stalled-request)
- [15. Final Integration and Verification](#15-final-integration-and-verification)
  - [15.1 R6 integration corrections](#151-r6-integration-corrections)
  - [15.2 Runtime regression record — December 3, 2026](#152-runtime-regression-record--december-3-2026)
  - [15.3 GDB verification of driver entry points](#153-gdb-verification-of-driver-entry-points)
  - [15.4 Reproduce an acceptance test](#154-reproduce-an-acceptance-test)
- [16. Known Limitations and Maintenance Guidance](#16-known-limitations-and-maintenance-guidance)
- [17. Documentation and Release Management](#17-documentation-and-release-management)

<div style="break-after: page; page-break-after: always;"></div>

## 1. Purpose and Scope

This manual is the final cumulative technical reference for System32's MPX implementation. It describes the operating system as integrated for R6, including the kernel foundation (R0), terminal and RTC services (R1), process control blocks and queues (R2), saved contexts and dispatch (R3), system processes and independent alarms (R4), integrated dynamic heap (R5), and interrupt-driven serial I/O (R6). It is intended for programmers maintaining, testing, or extending MPX, not merely users executing commands. The companion User Manual documents the interactive interface.

The central R6 change is that a process requesting serial I/O can block while the UART transfers data. Hardware interrupt handlers perform the device work; the system-call dispatcher observes completion and makes the requesting process eligible again. The implementation retains cooperative scheduling; it does not introduce timer-driven preemption. The final integration uses independent FIFO queues for receive and transmit operations so an outstanding terminal read does not prevent an alarm or other process from writing.

This document distinguishes actual December 3 R6 observations from inherited R5 implementation details and proposed maintenance tests. Code fragments identified as conceptual are explanatory, not replacements for repository source. The final source corrections were committed as `c7ccc9b` and merged into `main` as `0b67c21`; the README was updated in `299d192`. The final release tag is created separately after documentation and executable verification.

## 2. Source File Map

| File or directory | Responsibility |
|---|---|
| `kernel/kmain.c` | Boot initialization, heap registration, system process creation, COM1 opening and dispatcher entry. |
| `kernel/serial.c` | UART initialization, polled I/O helpers, DCB state, read-ahead, line editing, interrupt-driven transfers and interrupt dispatch. |
| `include/mpx/serial.h` | Device interface, DCB definition, completion and active flags, ring capacity, serial driver declarations. |
| `kernel/serial_isr.s` | Assembly entry/return for serial hardware interrupts. |
| `kernel/sys_call.c` | System-call handling, process dispatch, I/O request queues and completion processing. |
| `kernel/sys_call_isr.s` | Assembly software-interrupt entry and context restoration. |
| `include/sys_req.h` | System-call operation codes and user-facing `sys_req()` interface. |
| `include/mpx/pcb.h` | PCB, saved CPU context and embedded I/O request information. |
| `kernel/pcb.c` | PCB validation, allocation, queue insertion/removal, lookup and reclamation. |
| `kernel/heap.c`, `include/mpx/heap.h` | Managed heap, MCB lists, allocation, splitting and coalescing. |
| `include/memory.h`, `lib/core.c` | Allocator registration and allocation/free routing. |
| `kernel/rtc.c` | RTC access for date/time commands and alarms. |
| `user/command_handler.c` | Command parsing, terminal interface, queue/heap displays, process management and shutdown. |
| `user/core.c` | User-side system request wrapper and R3 demonstration processes. |
| `user/alarm.c`, `include/alarm.h` | Alarm creation, per-process data, context setup and execution. |
| `include/mpx/`, `kernel/` | Low-level GDT, IDT, interrupt and virtual-memory facilities. |
| `Makefile`, `make/` | Compilation, assembly, dependencies and linker configuration. |
| `mpx.sh` | QEMU launch, GDB server and host terminal restoration. |
| `doc/R6/`, `documents/` | Editable final documentation and submission PDF copies, respectively. |

The exact assembly instruction sequence and every inherited helper were not re-audited in the final R6 debugging session. Use the tagged source as the authoritative implementation.

## 3. Runtime Architecture

```text
  User processes: comhand, proc1–proc5, alarms, idle
                           |
                   sys_req / int 0x60
                           |
             sys_call / cooperative dispatcher
               |                         |
      PCB queues and contexts      per-port I/O queues
               |                         |
          managed heap              serial driver / DCB
                                         |
                                      UART / PIC
                                         |
                              serial_isr -> serial_interrupt
                              -> receive/transmit handlers
                                         |
                              completion flags -> sys_call
```

### 3.1 Process classes and priorities
MPX uses `SYSTEM_PROCESS` and `USER_PROCESS`. A lower numerical priority has higher scheduling precedence. PCB validation accepts priorities from **0 through 9**. The integrated system creates `comhand` as a system process at priority **0**, `idle` as a system process at priority **9**, and each alarm as a user process at priority **1**. The observed R3 demonstration processes also run at priority **1**.

| Process | Class | Priority | Entry point |
| --- | --- | --- | --- |
| `comhand` | System | 0 | `command_handler()` |
| `idle` | System | 9 | `r6_idle()` |
| `alarm000`, `alarm001`, … | User | 1 | `alarm_process(data)` |
| `proc1`–`proc5` | User | 1 | Corresponding R3 test function |

`RUNNING` processes are not stored in the Ready queue. The user-facing `show all` command prints the current running PCB separately, then prints the four real queues.

### 3.2 Four PCB queues
`kernel/pcb.c` maintains distinct queues for **Ready**, **Blocked**, **Suspended Ready**, and **Suspended Blocked** processes. Suspension is a separate attribute from the Ready/Blocked state. Ready, non-suspended PCBs are eligible for dispatch. `pcb_find()` searches all four queue heads; `pcb_insert()` selects a destination queue based on state and suspended status.

The I/O queues are distinct from these scheduling queues. A blocked PCB can be present in a scheduler queue and also be linked into a device request queue; the links must remain independent. Suspension changes eligibility but does not cancel an outstanding I/O request. On completion a suspended blocked process becomes suspended ready, rather than runnable immediately.

### 3.3 Cooperative scheduling model

`IDLE` yields voluntarily; `EXIT` terminates; `READ` and `WRITE` may block and dispatch another process. A hardware interrupt advances device work but does not itself choose the next application process. The idle process continually enters the system-call path when no other process is runnable, allowing completion flags to be handled without keyboard activity. CPU-bound code that never yields can delay dispatch even when the UART finishes a transfer.

## 4. Kernel Boot and System-Process Creation

### 4.1 Initialization sequence

The kernel begins with low-level serial initialization so boot diagnostics can use `klogv()` and `serial_out()`. It establishes GDT and IDT structures, initializes interrupt request handling and the PIC, enables interrupts, and initializes virtual memory. These facilities precede the managed heap and normal scheduling.

```c
initialize_heap(50000);
sys_set_heap_functions(allocate_memory, free_memory);
```

Allocator registration precedes creation of `comhand` and `idle`. After the PCBs are prepared, `serial_open(COM1, 19200)` enables interrupt-driven operation before the first dispatcher entry. Failure to create a system process or open COM1 prevents the normal dispatcher startup.

### 4.2 `create_system_process()`
The helper in `kernel/kmain.c` accepts the process name, C entry function, and priority. It calls `pcb_setup(name, SYSTEM_PROCESS, priority)`, initializes the saved context within the PCB's stack, marks the PCB Ready and not suspended, and calls `pcb_insert(p)`.

Its context initialization sets `cs = 0x08`, data/stack selectors to `0x10`, an initial stack pointer, `eip` to the supplied entry function, and `eflags = 0x0202`. This prepares the PCB to be dispatched as a runnable process.

```text
create_system_process("comhand", command_handler, 0);
create_system_process("idle", r6_idle, 9);
```

Creation failures are checked: if either helper call fails, `kmain()` logs the error and returns rather than entering the dispatcher.

### 4.3 Entering the dispatcher
After creating both PCBs, `kmain()` starts process scheduling with an x86 software interrupt:

```text
__asm__ volatile ("int $0x60" :: "a"(IDLE) : "memory");
```

This invokes the system-call path with the `IDLE` operation. In the integrated build, `kmain()` does not call `command_handler()` directly. Successful shutdown eventually returns control from the dispatcher toward the remaining `kmain()` shutdown messages and CPU halt.

### 4.4 The R6 idle process

The R6 boot path uses `r6_idle()` instead of the earlier diagnostic-printing idle routine. Its essential behavior is:

```c
static void r6_idle(void)
{
    for (;;) {
        sys_req(IDLE);
    }
}
```

This avoids continuously generating terminal writes while a read is pending and ensures the dispatcher revisits I/O completion processing. The priority-9 system PCB provides a runnable fallback when other processes are blocked.

## 5. Process Control Blocks and Lifecycle

### 5.1 PCB creation and validation
`pcb_setup()` in `kernel/pcb.c` rejects null/empty names, overlong names, invalid classes, priorities outside 0–9, and duplicate names among queued PCBs. It then uses `pcb_allocate()`, copies the process name, sets class, priority, `READY` state, and `NOT_SUSPENDED` status.

The PCB owns a process stack and saved context pointer; in R6 it also contains an embedded I/O request record. The final observed 72-byte PCB payload differs from the 48-byte R5 payload. The stack remains 1,024 bytes in the observed build.

### 5.2 Queue and state transitions

| Event | Resulting process state |
|---|---|
| Successful setup | Ready, not suspended |
| Dispatcher selects ready PCB | Running; removed from Ready queue |
| Voluntary yield with successor | Ready; saved context reinserted |
| Accepted I/O request | Blocked; request linked to device queue |
| Completed I/O | Ready, retaining suspension attribute |
| Suspend or resume | Changes suspension attribute and queue membership |
| Exit or eligible deletion | PCB removed, stack and PCB memory reclaimed |

Maintain the invariant that a PCB is not simultaneously in two scheduling queues. The currently running PCB is tracked separately. An outstanding I/O owner must remain valid until its device queue entry is removed.

### 5.3 PCB release and ownership

`pcb_free()` rejects null or still-queued PCBs and routes stack and PCB deallocation through `sys_free_mem()`. The R5 allocator registration supplies the deallocator. In R6 the command-level deletion guard rejects blocked PCBs, preventing a pending driver request from retaining a dangling pointer into a freed PCB or stack. This is a conservative safety policy, not implementation of I/O cancellation. Do not remove it without implementing cancellation and synchronization for both queued and active requests.

### 5.4 System-process protections

`comhand` and `idle` are system-class processes. User-level suspension, deletion and priority modification must respect system-process protection checks. The manual block/unblock commands and their help/dispatch branches are removed in R6: device operations, not user commands, determine I/O blocking.

## 6. System Calls and Context Switching

### 6.1 User-to-kernel interface

The inherited `sys_req(op_code op, ...)` wrapper collects the device, buffer and length for `READ`/`WRITE`, and invokes software interrupt `0x60`. The x86 register convention observed in the wrapper and dispatcher is:

| Register | On entry | On return |
|---|---|---|
| EAX | Operation code | Return value / transferred count or error |
| EBX | Device for READ/WRITE | Preserved according to context path |
| ECX | Buffer address | Saved context |
| EDX | Requested length | Saved context |

The wrapper contains a legacy fallback to `serial_poll()` or `serial_out()` when the kernel returns `-1` for READ/WRITE. Valid scheduled R6 I/O is handled in the kernel, not by that fallback. Avoid relying on it for asynchronous request handling.

### 6.2 Dispatcher state
`current_process` points to the PCB currently dispatched, while `original_context` preserves a context for returning when no process remains to dispatch. `next_ready()` reads the Ready queue head and removes it before dispatch. `dispatch(next)` marks the selected PCB `RUNNING`, records it as current, and returns the pointer to its saved CPU context.

### 6.3 `IDLE` operation
For `IDLE`, the dispatcher selects the next Ready PCB. If one exists and another PCB was running, it saves the previous process's current stack/context pointer, marks it Ready again, and re-inserts it. It then restores the selected PCB's saved context. If no Ready PCB exists, the current execution context is retained.

This mechanism explains why successive `show all` commands advanced `proc1`–`proc5` and eventually allowed both alarm processes to execute.

### 6.4 `EXIT` operation

The dispatcher frees the current PCB through `pcb_free()`, clears `current_process` and selects the next ready context. When no process remains, it returns the original kernel context. The allocator is registered before process creation, so ordinary PCB and stack releases use the managed heap. Reclamation was observed after the tested R6 process and alarm workloads.

### 6.5 Assembly boundary

`kernel/sys_call_isr.s` saves the interrupted register context, calls the C dispatcher, and restores the context selected by its return value. The GDB attachment in this session showed `pushad` in `sys_call_isr`. The saved context layout in `include/mpx/pcb.h` must match assembly stack order exactly. The complete register push/pop order was not independently re-audited during R6 finalization; do not change the context structure without checking both assembly paths.

## 7. Integrated Dynamic Memory Management

### 7.1 Memory Control Block structure and lists
`include/mpx/heap.h` declares `struct mcb` with `start` (first usable byte), `size` (usable bytes excluding the header), `next`, and `prev`. `kernel/heap.c` maintains separate address-ordered, doubly linked free and allocated lists. `mcb_insert()` inserts into address order, and `mcb_remove()` unlinks a block without returning its backing storage. The `mcb_free_head()` and `mcb_allocated_head()` accessors support read-only list traversal by the display commands.

### 7.2 Heap initialization and registration

`initialize_heap(size_t size)` reserves backing memory with `kmalloc(size + sizeof(struct mcb), 0, NULL)`, resets the lists and creates one free MCB with its usable start immediately after the header. The integrated heap has a 50,000-byte initial payload before system-process allocations. Register allocation/free functions immediately after initialization and before any PCB is created.

### 7.3 Allocation and splitting
`allocate_memory(size_t)` rejects a zero-size request and protects against integer overflow during 8-byte rounding. It searches the free list in address order, selecting the first block large enough for the rounded request (first-fit). When remaining space exceeds one MCB header, the block is split: an MCB is written after the allocated payload, and the remainder is inserted into the free list. Otherwise the full free block is consumed. The allocated block is added to the allocated list. The function returns the usable start address, or `NULL` on failure.

A block contains its MCB header immediately before its usable payload. For the observed 32-bit MPX layout, a header occupies 16 bytes (four 4-byte fields). For an illustrative historical R5 allocation of 100 bytes, the block uses 104 aligned payload bytes and the next header begins 104 bytes after that usable start address. The first returned address `0x0D000010` and next `0x0D000088` differ by 120 bytes (104-byte allocation + 16-byte header).

### 7.4 Deallocation and coalescing
`free_memory(void *)` rejects `NULL` and searches the allocated list for an exact usable start address, avoiding dereferencing an arbitrary supplied address. It removes the matching block from the allocated list, inserts it into the free list, then merges physically adjacent free blocks with the preceding and following free neighbors. A successful operation returns `0`; an invalid address or double-free returns a nonzero error.

### 7.5 Library memory interface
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

### 7.6 Heap displays and observed R6 layout

The current command handler exposes only `show allocated memory` and `show free memory`, using the MCB-list accessors and display helpers. The direct mutation commands were historical R5-Part1 tests and are not part of the R6 interface.

| Allocation at initial R6 prompt | Observed payload size |
|---|---:|
| First system PCB | 72 bytes |
| First stack | 1,024 bytes |
| Second system PCB | 72 bytes |
| Second stack | 1,024 bytes |
| Remaining free block | 47,744 bytes |

The initial heap payload minus two 72-byte PCBs, two 1,024-byte stacks and four 16-byte split headers equals 47,744 bytes. This agrees with the observed initial free block. The header calculation assumes the inherited 32-bit MCB layout. Exact addresses depend on the build and session. After the tested R3 processes and alarm workloads exited, the free list returned to the observed initial free amount.

### 7.7 Allocator invariants

Each MCB must be in exactly one list. Next/previous links and address order must agree; allocated and free payloads must not overlap; physically adjacent free blocks should coalesce. Invalid and double frees were exercised in R5, not exhaustively repeated in R6. The inherited generic-pointer relational ordering is toolchain-dependent and should be revisited for portability. Test low-memory paths and repeated I/O-owner creation and release before changing allocator behavior.

## 8. Serial Device Driver Architecture

### 8.1 UART and device mapping

The serial driver uses the x86 UART port registers via `inb()` and `outb()`. `serial_devno()` maps COM1–COM4 to DCB indices 0–3. The serial IRQ mapping in the supplied implementation uses IRQ4 for COM1/COM3 and IRQ3 for COM2/COM4. The runtime demonstration and GDB checks used COM1 at 19,200 baud; other ports were not independently exercised.

| Register | Function in the driver |
|---|---|
| RBR | Receive incoming byte |
| THR | Transmit outgoing byte |
| IER | Enable receive and transmit interrupts |
| IIR | Identify pending interrupt source |
| LCR | Set line format and access divisor latch |
| DLL / DLM | Baud-rate divisor bytes |
| MCR | Modem control, including interrupt output |
| LSR | Line status and transmitter readiness |
| MSR | Modem status |

RBR/THR and DLL share an offset; IER and DLM share another, depending on the divisor latch access bit. The open path sets the divisor from `115200 / speed`, then configures 8 data bits, no parity and one stop bit. Polled boot logging remains distinct from scheduled device requests.

### 8.2 Device Control Block

`include/mpx/serial.h` defines `struct dcb` and the driver interface. There is a DCB per serial port in `serial_dcb[4]`. The following table describes logical fields rather than reproducing an unverified final declaration verbatim.

| State | Meaning |
|---|---|
| `open` | Device is available for requests |
| `status` | Bitmask of active receive/transmit operations |
| `event` | Bitmask of completed operations awaiting dispatcher handling |
| `in_buf`, `in_size`, `in_count` | Active read buffer, capacity and received count |
| `out_buf`, `out_size`, `out_count` | Active write buffer, length and transmitted count |
| `ring`, `ring_in`, `ring_out`, `ring_count` | Read-ahead circular buffer and bookkeeping |
| `io_head[2]`, `io_tail[2]` | Per-direction FIFO head/tail PCB references |
| Editing state | Cursor position and escape sequence parsing for the active input line |
| Echo state | Buffered terminal echo/editing output and queue bookkeeping |

`SERIAL_IDLE = 0`, `SERIAL_READING = 1`, and `SERIAL_WRITING = 2`. The latter two are independent bits: simultaneous receive and transmit can be represented by their bitwise combination. Do not compare active state only against a single mutually exclusive enum value. Clear or test the relevant bit without changing the opposite direction. Fields shared with interrupt handlers require appropriate synchronization; `volatile` alone is not a general atomicity guarantee.

### 8.3 I/O Control Block

The PCB's embedded `struct iocb` (`pcb->io`) records the requested operation, device, buffer, length and next PCB in the device FIFO. The request remains associated with the blocked process, so the buffer must remain valid until completion. The scheduler queue and device FIFO use separate linkage.

| Field | Purpose |
|---|---|
| `dev` | Target serial device |
| `op` | READ or WRITE |
| `buffer` | Address supplied by the caller |
| `length` | Requested byte count |
| `next` | Next owner PCB in the direction-specific FIFO |

An embedded request avoids allocating an additional IOCB for each call. It assumes a process cannot issue a second synchronous request while its first request is blocked. Do not overwrite an active IOCB or free its owning PCB.

### 8.4 Opening and closing a device

`serial_open(dev, speed)` validates the device and rate, rejects an already-open device, initializes DCB counters, flags, buffers and queue heads/tails, installs `serial_isr` in the appropriate IDT vector, configures the UART, unmasks the PIC IRQ and enables receive interrupts. At boot, COM1 opens immediately before dispatch begins.

`serial_close(dev)` rejects invalid or closed devices, disables UART interrupt generation and masks the relevant PIC IRQ. The final cleanup also resets device state and I/O queue references so the shutdown path can release queued PCBs without retaining stale device references. Closing an active device during ordinary operation is not a tested general-purpose cancellation mechanism; the implemented call is used during confirmed shutdown.

### 8.5 Driver return values

The supplied driver/interface uses these return conventions. Driver start success is distinct from the eventual byte count returned by `sys_req()`.

| Routine | Success | Error cases |
|---|---|---|
| `serial_open` | 0 | -1 invalid device; -102 invalid rate; -103 already open |
| `serial_close` | 0 | -201 invalid or not open |
| `serial_read` | 0 (accepted) | -301 invalid/closed; -302 null buffer; -303 zero length; -304 busy |
| `serial_write` | 0 (accepted) | -401 invalid/closed; -402 null buffer; -403 zero length; -404 busy |
| `sys_req(READ/WRITE)` | Completed byte count | Negative error; no eligible replacement process can also produce -304/-404 |

Use the repository header and implementation when changing this API; not all negative paths were reproduced in the final session.

## 9. Interrupt-Driven Input and Output

### 9.1 Read request initialization

`serial_read(dev, buf, len)` validates the device, open state, buffer and length, and checks the receive-active bit. It installs the input buffer and capacity, resets received count and editing state, marks receive active and clears the previous receive-completion bit. It consumes previously buffered characters from the read-ahead ring while protecting that operation from concurrent receive updates. The shared character-acceptance logic handles both buffered and live input. If the line or requested limit is complete, the receive-active bit is cleared and the receive event set; otherwise receive interrupts finish the request later.

### 9.2 Read-ahead ring buffer

The final ring capacity is 256 bytes. `ring_in` identifies the next insertion slot, `ring_out` identifies the oldest unread byte, and `ring_count` distinguishes empty and full states. Index advancement wraps modulo `SERIAL_RING_SIZE`. Incoming bytes can therefore be preserved when no read is active and delivered during a later read. The final implementation enlarged the ring from 64 bytes to reduce lost characters in pasted command batches. Buffering is finite: do not claim unlimited lossless input, and test overflow policy separately.

### 9.3 Input interrupt and line editing

`serial_input_interrupt()` reads the UART receive register and passes the character to the active read logic or stores it in the read-ahead ring when no read is active. The final shared `accept_character()` helper handles printable insertion, backspace, Enter, cursor-left/right escape sequences and forward delete. The cursor and input length are distinct: moving the cursor does not itself add characters. Editing must maintain capacity and produce consistent terminal echo. Unsupported control sequences are ignored rather than interpreted as ordinary command text. Command history is not implemented.

The final implementation uses a separate 1,024-byte echo queue so editing feedback does not require a blocking write or direct polling in the hardware ISR. The transmitter drains echo through interrupts. This supports interactive echo while ordinary writes and reads are active; finite echo capacity and partially typed lines interrupted by asynchronous messages remain limitations.

### 9.4 Write request initialization

`serial_write(dev, buf, len)` validates the arguments and transmit-active state, stores the caller's buffer and length, initializes the output count to zero, sets the transmit-active bit, clears its completion bit and enables the UART transmitter-holding-register-empty interrupt. The final version deliberately moves the first-byte transfer into the transmit interrupt path rather than spinning on the UART in the start routine. This differs from the earlier R6 starter implementation and may differ from the assignment's prescribed first-byte sequence; validate that design against the grading handout before modifying it.

### 9.5 Transmit interrupt and completion

`serial_output_interrupt()` advances the current transmit operation whenever the UART can accept a character. It sends bytes in order, increments the count and signals completion after the last byte has been handed to the UART and the following transmitter-ready condition occurs. The output handler prioritizes finishing a started ordinary write, then queued editing echo, then starting a waiting write. This reduces interleaving inside a single write. It disables unnecessary transmit interrupts when no work remains. The receive state and event must remain unaffected by transmit completion.

This is a logical transfer completion based on the UART's transmit-ready condition, not an assertion that the physical wire has finished shifting the final stop bit. The dispatcher returns the completed count to the owning process.

### 9.6 First-level interrupt dispatch

`kernel/serial_isr.s` supplies the hardware interrupt entry/return boundary. The C `serial_interrupt()` examines open DCBs, reads IIR, and services pending causes. The supplied interrupt dispatcher recognizes:

| IIR cause (masked with `0x0E`) | Action |
|---|---|
| `0x04` | Receive data available: invoke input handler |
| `0x0C` | Receive timeout: invoke input handler |
| `0x02` | Transmit holding register empty: invoke output handler |
| `0x06` | Read line status to service status interrupt |
| `0x00` | Read modem status to service status interrupt |

IIR bit 0 set indicates no pending interrupt. The hardware path must acknowledge the PIC and return through the assembly interrupt boundary. Avoid `sys_req()`, `serial_out()`, or `klogv()` inside hardware handlers; nested scheduling or polled output there can compromise device state and latency. Handler entry was verified in GDB; instruction-by-instruction interrupt acknowledgment, all IIR causes and shared-IRQ behavior were not separately audited in the final test.

## 10. I/O Scheduling and Completion

### 10.1 Request submission

The READ/WRITE branch in `kernel/sys_call.c` extracts parameters from the saved context. It validates the caller, device, open flag, buffer and length. It obtains a replacement ready process before blocking the caller. If no replacement exists, it returns an error instead of stranding the CPU. The idle process normally supplies a fallback.

The caller's embedded IOCB is populated and appended to the appropriate FIFO (index 0 for READ, index 1 for WRITE). If the direction has no queued owner, the driver starts the request; otherwise it waits behind the existing owner. On a start error, the caller remains running and the previously selected ready PCB is restored to its queue. On acceptance the caller's stack/context pointer is saved, its state becomes BLOCKED, it is inserted into the scheduling queue, and the dispatcher restores the replacement context.

### 10.2 Completion processing

The system-call path scans DCBs and both directions. A completed active owner is identified by its direction-specific event flag after the active flag clears. The dispatcher records the appropriate input/output byte count before starting another operation, clears the event, removes the IOCB from its FIFO, clears stale request linkage, writes the result to the saved context's EAX, removes the PCB from its blocked scheduling queue and reinserts it as Ready. Suspension remains independent. A waiting request may then start. If a queued start fails, the error is returned to its owner through the saved context instead of leaving it permanently blocked.

The following pseudocode describes the lifecycle, not literal source:

```text
process requests READ or WRITE
    validate parameters and find a replacement ready process
    start or enqueue request in the appropriate direction FIFO
    save requesting process context; mark BLOCKED
    dispatch another process

hardware interrupt
    transfer or accept bytes
    on completion: clear active bit; set corresponding event bit
    acknowledge interrupt and return

next system-call entry
    observe completion or start waiting request
    capture result; unlink completed owner
    store result in saved EAX; change owner to READY
    preserve suspension; reinsert into scheduling queue
    continue system-call scheduling
```

An immediate read satisfied by buffered data follows the same completion path. The final completion handling processes ready results and advances waiting requests without requiring the command handler to submit another read. The hardware ISR does not manipulate scheduling queues directly.

### 10.3 Why independent direction queues are used

A single FIFO with a long-lived READ at its head can prevent a later WRITE from starting until the user presses Enter. This manifested during alarm testing. The final integration separates FIFO ordering by operation direction and uses independent status/event bits. A receive operation may remain pending while a write is serviced. Ordering is FIFO within each direction, not a single total order across both directions. This is a deliberate design choice; exact compliance with any requirement for a single device-wide IOCB queue has not been confirmed.

### 10.4 Request ownership and synchronization

The following invariants are critical:

- A direction's head and tail must both be null when its FIFO is empty.
- Each pending request has a live owner and a valid buffer until completion.
- Active operation and completion bits refer to the correct direction and current head owner.
- Capture the transferred count before another request resets its counters.
- Unlink completed owners before freeing them or accepting another request from them.
- Do not manually move a blocked process to Ready while its IOCB remains pending.
- Protect shared ring, echo and flag updates from interrupt races; preserve the intended interrupt state.

The tested runtime supports ordinary simultaneous receive/transmit behavior, but exhaustive race, saturation and cancellation testing has not been performed.

## 11. Command Handler and Terminal Integration

### 11.1 Command loop

`command_handler()` is the priority-0 system process. It yields automatically, prints the prompt and calls `sys_req(READ, COM1, ...)` to obtain a command. In R6 it blocks during the pending read; another process or the idle process can run. Once input completes, the returned count and command buffer are used for parsing and dispatch. Output helpers use scheduled WRITE requests. The command handler should not rely on legacy polling for normal terminal interactions.

### 11.2 Command groups and interface changes

| Group | Current commands |
|---|---|
| General | `help`, `help <command>`, `version`, `shutdown` |
| RTC | `get time`, `set time`, `get date`, `set date` |
| Processes | `load`, `loadr3`, `loadr3 suspended`, `delete`, `suspend`, `resume`, `resume all`, `set priority` |
| Queue display | `show pcb`, `show ready`, `show blocked`, `show all` |
| Heap display | `show allocated memory`, `show free memory` |
| Alarm | `alarm hh:mm:ss <message>` |

`block` and `unblock` are removed from command dispatch and help. `yield`, `allocate memory` and `free memory` are also not current user commands. `show blocked` remains useful for inspecting automatic I/O waiting. The version reports R6 1.0 and compilation date/time. See the User Manual for exact syntax, examples and error handling.

### 11.3 Queue displays and output grouping

`show all` prints the current running PCB separately from the four scheduler queues; `show_queue()` represents an empty queue as `No processes.`. The final integration groups the count and message for `loadr3` and `resume all` into a single WRITE rather than splitting the line across separate scheduling points. This reduces output fragmentation, but multi-write displays from different processes can still interleave.

### 11.4 Deleting blocked processes

The final `cmd_delete` checks for a blocked state and refuses deletion. Pending or active I/O can reference the PCB and its stack; deleting them without cancellation would create invalid memory references. Protected system-process restrictions also remain in force. Suspend/resume may change scheduling eligibility, but do not discard requests. A general cancellation API is a potential future extension.

## 12. Independent Alarm Subsystem

### 12.1 Public API and command routing
`include/alarm.h` declares:

```text
int alarm_create(const char *args);
```

The command handler recognizes an `alarm` command and passes its arguments to `alarm_create(args)`. The accepted syntax is `alarm hh:mm:ss <message>` using 24-hour time.

### 12.2 Per-process data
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

### 12.3 Parsing and validation
`alarm_create()` checks the input length, literal colon positions in `hh:mm:ss`, digit positions, the separator space, and the time bounds (**hours 00–23; minutes and seconds 00–59**). It skips leading spaces in the message, rejects empty messages, and rejects messages of length 100 or more. On invalid input it prints an explanatory error and returns `-1`; success returns `0`.

The implementation treats the requested time as a time **on the current day**, without waiting until tomorrow if that clock time has already passed.

### 12.4 Unique PCB names and initial context
`alarm_create()` searches for an available name using the fixed eight-character pattern `alarm000` through `alarm999`, checking `pcb_find(name)` before selecting a name. The first two alarms in the test log were created as `alarm000` and `alarm001`.

Each alarm is created through:

```text
p = pcb_setup(name, USER_PROCESS, ALARM_PRIORITY);
```

Its `alarm_data` is placed near the high end of the process stack. The code then constructs a C-style initial call frame containing an argument pointer, allocates an initial `struct context` lower on that stack, zeroes it, initializes segment registers, `esp`, `ebp`, `eip = alarm_process`, and `eflags = 0x202`, and saves the context location in `p->stack_pointer`. Finally it sets `READY`, sets `NOT_SUSPENDED`, and calls `pcb_insert(p)`.

This allows **multiple different PCBs to execute the same `alarm_process()` function**, with distinct per-process times and messages, as required by R4.

### 12.5 Execution loop and R6 output

`alarm_process()` reads the RTC, converts the current time to seconds since midnight and compares it with `target_seconds`. Before the target it yields through `sys_req(IDLE)`. When `now >= target_seconds`, it formats the timestamp and message, writes them using scheduled COM1 output, and exits. An earlier target is already due today; there is no date-based next-day policy.

R6's independent transmit path lets an alarm write while `comhand` waits for keyboard input. The final alarm output appends a fresh `MPX>` prompt after its message. It does not reconstruct a partially typed line; the display can be disturbed if the alarm fires during editing. Each alarm's buffer remains valid on its process stack while its write is blocked. The alarm must wait for `sys_req(WRITE)` to return before exiting.

### 12.6 Verification and maintenance

An alarm was observed firing without further keyboard input and returning to a fresh prompt. After the tested processes and alarms completed, heap free space returned to its initial R6 value. Retain the independent per-alarm data layout and avoid sharing a single global message buffer. To support next-day alarms, store dates or specify a rollover policy rather than comparing seconds since midnight alone.

## 13. Shutdown and Resource Cleanup

### 13.1 Confirmation

`cmd_shutdown()` yields, prints the confirmation prompt and reads into a small bounded buffer. It accepts `yes` or `y`; other input cancels. On confirmation it prints `Exiting command handler...` before closing the serial device, so scheduled output can complete before interrupts are disabled.

### 13.2 Device and PCB cleanup

The final shutdown integration calls `serial_close(COM1)` before clearing the Ready, Blocked, Suspended Ready and Suspended Blocked queues. Clearing the device queue references first prevents the driver from retaining pointers to subsequently freed PCBs. `clear_queue()` removes each PCB and invokes `pcb_free()`. The inherited helper does not inspect every free return value; normal shutdown was tested, not every cleanup failure path.

### 13.3 Final context and halt

The command handler exits with `sys_req(EXIT)`. With no remaining runnable processes the dispatcher restores the original context. The kernel's low-level shutdown logging then runs and QEMU returns to the host shell. The observed sequence on December 3 was:

```text
MPX> shutdown
Shut down MPX? Type "yes" to confirm: y
Exiting command handler...
klogv: Starting system shutdown procedure...
klogv: Halting CPU...
```

The GDB run also reported that the inferior exited normally. This establishes the observed normal shutdown path; arbitrary active-I/O cancellation and recovery from failed PCB cleanup were not tested.

## 14. Build, Run and Debug

### 14.1 Build environment

System32 uses a 32-bit x86 freestanding C/assembly toolchain, NASM, a compatible ELF linker, QEMU and Git. GDB must support the i386 ELF target. The development Mac used `i386-elf-gdb` 17.2. The build configuration in `make/` is authoritative for compiler and linker flags. Build from the repository root:

```bash
make clean && make
./mpx.sh
```

`make` must succeed before launching. `mpx.sh` checks whether the kernel is up to date and runs `qemu-system-i386 -nographic -kernel kernel.bin -s`; it restores host terminal settings on normal completion. `kernel.bin` is the executable artifact. Rebuild from the exact final source commit before publication and verify that the executable in the release is current.

### 14.2 Debugger connection

In terminal 1:

```bash
./mpx.sh -S
```

In terminal 2:

```bash
i386-elf-gdb kernel.bin
```

At the GDB prompt enter separately:

```text
set pagination off
target remote localhost:1234
```

`-s` starts the GDB server on port 1234; `-S` pauses the guest before execution. GDB commands belong in terminal 2; MPX commands belong in terminal 1. A multiline paste at the interactive GDB prompt can be interpreted incorrectly; use a command file for batch setup.

### 14.3 Automated function-entry verification

The following shell script generates a GDB command file that prints a marker on the first hit of each breakpoint and continues automatically. Run this instead of the manual connection in terminal 2 for a fresh paused QEMU instance.

```bash
python3 - <<'PY'
from pathlib import Path
functions = [
    "serial_open", "serial_read", "serial_write", "serial_isr",
    "serial_interrupt", "serial_input_interrupt",
    "serial_output_interrupt", "serial_close"
]
commands = ["set pagination off", "target remote localhost:1234"]
for i, name in enumerate(functions, 1):
    commands += [f"break {name}", "commands", "silent",
                 f'printf "VERIFIED: {name}\n"',
                 f"disable {i}", "continue", "end"]
commands.append("continue")
Path("/tmp/r6-test.gdb").write_text("\n".join(commands) + "\n")
PY
i386-elf-gdb -q kernel.bin -x /tmp/r6-test.gdb
```

After startup, enter `version`, `loadr3` and then `shutdown` in the MPX terminal; confirm with `y`. Inspect the marker output in GDB. The actual verification used a separate first stop at `serial_open` and a subsequent automated run for the other seven functions. The fresh-boot script is a reproduction procedure, not a claim that it was run exactly as shown.

### 14.4 Inspecting a stalled request

Stop the target with Ctrl-C in GDB and inspect the current PCB, DCB, active and completion bits, queue heads/tails and transfer counts:

```text
print serial_dcb[0]
print current_process
bt
info registers
```

Compare the FIFO owner and expected count with the saved context. Resume with `continue`. Breakpoint stops change real-time behavior; do not interpret timing measured while stopped as ordinary runtime latency.

## 15. Final Integration and Verification

### 15.1 R6 integration corrections

| Observed issue | Integration change |
|---|---|
| Input lacked interactive editing | Shared character-acceptance logic and interrupt-driven echo |
| Alarm output waited for Enter | Separate READ/WRITE FIFOs and independent active/completion bits |
| Pasted command batches lost bytes | Enlarged receive ring to 256 bytes |
| Status lines fragmented | Grouped selected count/status messages into a single write |
| Alarm output left no fresh prompt | Added a prompt after the asynchronous message |
| Deletion could invalidate an outstanding request | Reject blocked PCB deletion |
| Device references survived into shutdown cleanup | Close device before freeing scheduling queues |
| Obsolete commands and version text | Removed block/unblock and updated version to R6 1.0 |

The final corrections changed `include/mpx/serial.h`, `kernel/serial.c`, `kernel/sys_call.c`, `user/alarm.c`, and `user/command_handler.c`. The final boot path was retained from the team's earlier R6 integration.

### 15.2 Runtime regression record — December 3, 2026

| Test | Observed outcome |
|---|---|
| Build and boot | Clean compilation/linking and R6 startup succeeded |
| Version/help | R6 1.0; block/unblock absent from current help |
| Keyboard and batch input | Echo/editing worked; final arrow-editing check reported successful; command batch executed |
| RTC | Current time and date displayed |
| Queue displays | Ready, Blocked and all-queue commands executed |
| R3 demonstration | All five processes loaded, dispatched and exited |
| Suspended loading and resumption | Suspended processes created; priority/deletion/resume sequence executed |
| Memory displays | Four initial allocations and 47,744 bytes free observed |
| Memory reclamation | Free amount returned to baseline after tested processes and alarms |
| Asynchronous alarm | Message delivered without additional keyboard input; fresh prompt appeared |
| Shutdown | Confirmation accepted; shutdown/halt logs and return to host shell |

The latest recorded runtime check included `version`, `loadr3` and `shutdown`, with compilation time `Dec 3 2026 at 22:52:03`. All five demonstration processes exited. A full repeat of every older command after the last keyboard-editing change was not recorded.

### 15.3 GDB verification of driver entry points

| Function | Observed address | Result |
|---|---|---|
| `serial_open` | `0x1006ec` | Hit with COM1, 19200 baud |
| `serial_read` | `0x100aff` | Hit |
| `serial_write` | `0x1011ef` | Hit |
| `serial_isr` | `0x100050` | Hit |
| `serial_interrupt` | `0x101676` | Hit |
| `serial_input_interrupt` | `0x101319` | Hit |
| `serial_output_interrupt` | `0x1014da` | Hit |
| `serial_close` | `0x100969` | Hit |

The addresses are specific to the tested executable. The first `serial_open` stop occurred at `kernel/serial.c:177`. The subsequent automated run printed:

```text
VERIFIED: serial_isr
VERIFIED: serial_interrupt
VERIFIED: serial_input_interrupt
VERIFIED: serial_output_interrupt
VERIFIED: serial_write
VERIFIED: serial_read
VERIFIED: serial_close
[Inferior 1 (process 1) exited normally]
```

All eight entry points were observed across two debugger checks. This demonstrates path execution, not all branch conditions, register restoration, byte counts, queue ordering or interrupt acknowledgment sequences. Later GDB undefined-command messages resulted from entering MPX commands in the debugger, not guest OS failures.

### 15.4 Reproduce an acceptance test

In a fresh MPX session, record the baseline heap and exercise the interface:

```text
version
help
get time
get date
show all
show allocated memory
show free memory
loadr3 suspended
show ready
set priority proc1 3
delete proc5
resume all
```

Wait for the remaining processes to exit. Choose a near-future alarm target using `get time` and leave the terminal at the prompt without pressing Enter again. Verify delivery and inspect `show all` and `show free memory`. Exercise backspace, left/right arrows and forward delete with a harmless command. Check that old block/unblock commands are unrecognized. Finish with confirmed shutdown. This is a consolidated reproduction procedure, not an additional recorded test run.

## 16. Known Limitations and Maintenance Guidance

| Area | Boundary or follow-on check |
|---|---|
| Scheduler | Cooperative; a process that never yields may delay completion dispatch. No timer preemption. |
| Queue design | FIFO per direction, not global device FIFO; check grading specification. |
| Write start | First byte is sent by transmit interrupt in the final correction; check specification wording. |
| Device coverage | COM1 exercised; other COM ports and shared IRQ behavior need testing. |
| Input and echo | Finite 256-byte ring and 1,024-byte echo queue; saturation and burst behavior not exhaustively tested. |
| Line editing | No history; asynchronous alarm output can disturb an unfinished displayed line. |
| Synchronization | Review interrupt-state preservation, shared flags, lost-event risks and index updates under simultaneous activity. |
| Cancellation | Blocked deletion rejected; general cancellation and close/reopen under load not verified. |
| Heap | Tested recovery is not a long-duration leak audit; stress failure and repeated process churn. |
| Alarms | Time-of-day only; no recurring or dated alarms or explicit next-day rollover. |
| Output | Some boot messages appeared truncated in one transcript; verify separately if reproduced. |
| Debugger evidence | Entry hits do not establish all driver internals or exact assignment compliance. |

When modifying the driver, first test isolated read/write operations, then concurrent receive/transmit, multiple queued owners, buffer-full conditions, completion while suspended, and shutdown. Confirm heap recovery after each workload. Verify that no ISR calls a system request or polled output routine. Inspect PIC acknowledgment and assembly context layout against the source before changing low-level code. Preserve the working release and use a separate branch for experiments.

## 17. Documentation and Release Management

The final documentation consists of the User Manual, this Programmer's Manual and the Team Contributions Report. Maintain Markdown and original PDF exports in `doc/R6/`, with copies of the three PDFs in `documents/`. Older documentation remains in its respective release directories. Do not include obsolete R5 PDF copies in the final submission directory.

The R5 tags remain historical checkpoints. The R6 tag must identify the exact commit containing corrected source, current executable and final documentation. Verify the clean build and commit contents before publishing the tag and GitHub release. The instructor's stated deadline is December 4, 2026 at 8:00 AM; no resubmissions are permitted. Only one team member needs to submit the release link. Publication is not asserted by this manual.

For individual attribution, consult the companion Contributions Report and repository history. The final integration commit and debugger transcript establish the documented corrections and tests; they do not substitute for individual team attribution.

---

**End of MPX R6 Programmer's Manual**
