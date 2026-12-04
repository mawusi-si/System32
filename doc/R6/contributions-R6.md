# MPX R6 — Team Contributions

**System32 — MPX Operating System**  
**West Virginia University | CS 450: Operating Systems Structure**  
**Module:** R6 — Interrupt-Driven I/O and Final System Integration  
**Date:** December 3, 2026  
**Scope:** Final R6 implementation and system integration

---

## 1. Contribution Summary

| Member | Main Contributions |
|---|---|
| Mawusi | Serial device driver, DCB, ring buffer, and serial open/close/read/write functions |
| Jake | Serial interrupt service routine and hardware interrupt handlers |
| Tyler | IOCBs, I/O request queues, scheduling, completion handling, and system-call integration |
| Finan | Final integration, bug fixes, testing, documentation, and release preparation |

## 2. Mawusi — Serial Device Driver

- Implemented the Device Control Block (DCB) and serial input ring buffer.
- Implemented `serial_open()` and `serial_close()` for device initialization and shutdown.
- Implemented `serial_read()` and `serial_write()` for serial I/O requests.

## 3. Jake — Interrupt Handling

- Implemented the serial interrupt service routine (`serial_isr`).
- Implemented `serial_interrupt()` to identify and route serial interrupts.
- Implemented `serial_input_interrupt()` and `serial_output_interrupt()` to handle received and transmitted characters.

## 4. Tyler — I/O Scheduling and System Calls

- Implemented I/O Control Blocks (IOCBs) and queued I/O requests.
- Integrated READ and WRITE requests into the system-call dispatcher.
- Implemented I/O completion handling and automatic process blocking and unblocking.

## 5. Finan — Integration, Testing, and Documentation

- Integrated and corrected the R6 serial driver, interrupt handling, and I/O scheduling.
- Fixed keyboard echo, line editing, input buffering, and alarm output issues.
- Removed the manual Block and Unblock commands and updated shutdown and command handling.
- Tested process scheduling, memory reclamation, alarms, and shutdown in QEMU.
- Verified all eight serial driver functions using GDB breakpoints.
- Updated the README, User's Manual, Programmer's Manual, and Team Contributions report for the final release.

## 6. Final R6 Testing Results

| Test | Result |
|---|---|
| MPX kernel build and boot | Passed |
| Interrupt-driven serial input and output | Passed |
| Keyboard echo and line editing | Passed |
| R3 process loading and scheduling | Passed |
| Process suspension, resumption, and deletion | Passed |
| R4 independent alarm execution | Passed |
| R5 memory display and reclamation | Passed |
| Removal of Block and Unblock commands | Passed |
| GDB device driver function-entry verification (8/8) | Passed |
| System shutdown | Passed |

Results reflect the tested scenarios and debugger function-entry checks, not exhaustive testing of every I/O condition.

## 7. Release Information

**Final release — `R6`**

- Integrated interrupt-driven serial I/O and automatic I/O scheduling.
- Retained the core functionality developed throughout R1–R5.
- Completed final integration and functional testing.
- Final documentation prepared; tagging and release publication pending.

---

**End of MPX R6 Team Contributions**
