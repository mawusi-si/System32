# MPX R5 — Team Contributions

**System32 — MPX Operating System**  
**West Virginia University | CS 450: Operating Systems Structure**  
**Module:** R5 — Memory Management  
**Date:** November 10, 2026  
**Scope:** Phase 1 completed work; Phase 2 not yet verified

---

## Contribution Summary

| Member | R5 responsibility | Phase 1 evidence |
|---|---|---|
| Mawusi | Heap structures, initialization, free/allocated lists, list-display commands | Commit `1ec609c`; implementation reviewed and initial heap observed |
| Jake | First-fit allocation, block splitting, Allocate Memory command | Commit `b25f25e`; allocation and error cases tested |
| Tyler | Freeing, adjacent-block merging, Free Memory command | Commit `ae9e8d2`; deallocation and invalid/double-free cases tested |
| Finan | Integration verification, Phase 1 testing, version and text corrections, documentation | QEMU test transcript and documentation updates |

## Mawusi — Heap Initialization and Structures

- Implemented the Memory Control Block (MCB) with usable start address, size, and doubly linked list pointers.
- Created the free and allocated lists and the block insertion/removal helpers.
- Implemented `initialize_heap(size_t)` using `kmalloc()` and added `initialize_heap(50000)` during MPX module initialization.
- Implemented `show free memory` and `show allocated memory` commands.

## Jake — Memory Allocation

- Implemented `allocate_memory(size_t)` with first-fit search of the free list.
- Added 8-byte request alignment, free-block splitting, and MCB/list updates.
- Implemented the `allocate memory <size>` command with address display.
- Added rejection for invalid or unsatisfiable requests.

## Tyler — Memory Deallocation

- Implemented `free_memory(void *)` with validation of allocated-block start addresses.
- Returned freed blocks to the free list and coalesced adjacent free blocks.
- Implemented the `free memory <hex-address>` command and error messages.
- Handled invalid addresses and double-free attempts.

## Finan — Testing and Documentation

- Reviewed the R5 implementation and verified the three teammates' functions were present in source.
- Built the kernel and booted MPX using the project launch script, `./mpx.sh`.
- Tested allocations of 100, 200, and 300 bytes; list displays; block splitting and 8-byte alignment.
- Tested freeing, merging back into one 50,000-byte block, complete heap reuse, zero and oversized requests, invalid addresses, and double-free attempts.
- Updated the MPX version string to R5 and corrected the Allocate Memory usage typo.
- Organized release-specific documentation and prepared the R5 manuals and contributions record.

## Phase 2 — Pending Work

Phase 2 requires integration through `sys_set_heap_functions(allocate_memory, free_memory)`, removal of the user-facing Allocate and Free commands, retention of the two Show commands, and regression testing of R1–R4 functionality. **Do not credit this work as complete until implemented and tested.** Update this record after Phase 2 verification and the final tagged release.
