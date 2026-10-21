# MPX Contributions

## Jake

### R3

- Built and tested the standalone R3 system.
- Tested the R3 dispatcher and process execution.
- Verified that `loadr3` successfully loaded all five test processes.

---

## Tyler

### R3

- Tested `yield` and confirmed 15 process dispatches and five process exits.
- Verified that execution returned to the command handler after the test processes terminated.

---

## Finan

### R3

- Tested process suspension, resumption, and PCB management during integration testing.
- Reviewed `kernel/sys_call.c` and `kernel/sys_call_isr.s`.
- Prepared the R3 User Manual and Programmer's Manual.
- Organized the project documentation for the R3 release.

---

## Mawusi

### R3

- Implemented the R3 process dispatcher.
- Worked on the system call interrupt handler and context switching.
- Implemented support for `IDLE` and `EXIT` system requests.
- Worked on process context initialization and loading the R3 test processes.
- Added process-loading commands to the command handler.
- Integrated process dispatching with the existing PCB subsystem.

---