# MPX Contributions

## Jake

### R1

- Worked on the Programmer Manual.
- Worked on the User Manual.
- Worked on the Contributions document.
- Tested the completed MPX R1 system with the team.

### R2

- Implemented the Process Control Block structure and related constants in `pcb.h`.
- Implemented PCB management functions including `pcb_allocate()`, `pcb_free()`, `pcb_setup()`, `pcb_find()`, `pcb_insert()`, and `pcb_remove()`.
- Implemented the Ready, Blocked, Suspended Ready, and Suspended Blocked queues.
- Implemented priority ordering for Ready queues and FIFO ordering for Blocked queues.
- Implemented process-management commands for creating, deleting, blocking, unblocking, suspending, resuming, and changing process priorities.
- Implemented PCB display commands including `show pcb`, `show ready`, `show blocked`, and `show all`.
- Integrated the R2 PCB and process-management functionality into the existing MPX command handler.

---

## Tyler

### R1

- Worked on `serial_poll()` and serial input handling.
- Worked on backspace, delete, and arrow-key input.
- Tested serial polling and command-line input.
- Tested the completed MPX R1 system with the team.

### R2

- Completed the R2 User Manual.
- Worked on the R2 Programmer Manual.
- Documented the new PCB, queue, and process-management functionality.
- Helped review the completed R2 documentation.

---

## Finan

### R1

- Debugged and tested `serial_poll()` and keyboard input.
- Integrated and tested the Command Handler and Real-Time Clock after pulling partner changes.
- Tested `command_handler()` and the R1 commands.
- Tested keyboard editing, including backspace, delete, and arrow keys.
- Updated the Programmer Manual, User Manual, and Contributions document.
- Performed build and runtime testing of the completed R1 system.

### R2

- Debugged and tested the R2 PCB and process-management functionality.
- Fixed issues with PCB allocation and stack initialization.
- Debugged and tested PCB creation, deletion, blocking, unblocking, suspension, resumption, and priority changes.
- Tested Ready, Blocked, Suspended Ready, and Suspended Blocked queue behavior.
- Tested priority ordering and FIFO ordering.
- Tested system-process restrictions and invalid command handling.
- Fixed and tested the R2 `help` command entries.
- Verified that the R1 commands continued to work correctly after the R2 changes.

---

## Mawusi

### R1

- Worked on the Command Handler and `command_handler()`.
- Worked on the `help`, `version`, `shutdown`, and date/time commands.
- Worked on `rtc_get_time()`, `rtc_set_time()`, `rtc_get_date()`, and `rtc_set_date()`.
- Worked with the RTC hardware for date and time operations.
- Tested the Command Handler and Real-Time Clock.
- Tested the completed MPX R1 system with the team.

### R2

- Updated and reviewed the Programmer Manual, User Manual, and Contributions document.
- Reviewed the User Manual and Programmer Manual.
- Debugged issues in the R2 implementation.
- Tested the R2 process-management commands.
- Performed build and runtime testing of the completed R2 system.