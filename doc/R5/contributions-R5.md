
# MPX R5 — Team Contributions

**System32 — MPX Operating System**  
**West Virginia University | CS 450: Operating Systems Structure**  
**Module:** R5 — Memory Management  
**Date:** November 10, 2026  
**Scope:** Phase 1 and Phase 2

---

## 1. Contribution Summary

| Member | Main Contributions |
|---|---|
| Mawusi | Heap initialization, Memory Control Blocks (MCBs), free and allocated lists, and Show Memory commands |
| Jake | Memory allocation, first-fit algorithm, block splitting, and Allocate Memory command |
| Tyler | Memory deallocation, merging free blocks, and Free Memory command |
| Finan | Integration, testing, documentation, and release preparation |

## 2. Mawusi — Heap Initialization and Structures

- Implemented the Memory Control Block (MCB) structure.
- Created the free and allocated memory lists.
- Implemented `initialize_heap()` and initialized the 50,000-byte heap.
- Implemented the `show allocated memory` and `show free memory` commands.

## 3. Jake — Memory Allocation

- Implemented `allocate_memory()` using the first-fit allocation algorithm.
- Added 8-byte memory alignment and block splitting.
- Implemented the Phase 1 `allocate memory` command.
- Handled invalid allocation requests.

## 4. Tyler — Memory Deallocation

- Implemented `free_memory()` to release allocated memory.
- Added merging of adjacent free memory blocks.
- Implemented the Phase 1 `free memory` command.
- Handled invalid memory addresses and double-free attempts.

## 5. Finan — Integration, Testing, and Documentation

### Phase 1

- Tested memory allocation, freeing, and error handling in QEMU.
- Updated the version, organized the documentation, and pushed the `R5-Part1` tag.

### Phase 2

- Connected the heap manager to MPX and removed the Phase 1 Allocate/Free commands.
- Tested processes, memory reuse, alarms, and shutdown; updated the manuals.

## 6. Phase 2 Testing Results

| Test | Result |
|---|---|
| MPX kernel build and boot | Passed |
| Heap integration | Passed |
| PCB and stack allocation | Passed |
| Memory freeing and reuse | Passed |
| Show Allocated Memory | Passed |
| Show Free Memory | Passed |
| Removal of Allocate/Free commands | Passed |
| R3 process loading and scheduling | Passed |
| R4 alarm functionality | Passed |
| System-process protection | Passed |
| System shutdown | Passed |

## 7. Release Information

**Phase 1 — `R5-Part1`**

- Standalone memory manager.
- Four memory management commands.
- Tested, committed, tagged, and pushed.

**Phase 2 — `R5-Part2`**

- Memory manager integrated into MPX.
- Allocate and Free commands removed.
- Show Allocated and Show Free commands retained.
- Integration and regression testing completed.
- Final release pending.

---

**End of MPX R5 Team Contributions**
