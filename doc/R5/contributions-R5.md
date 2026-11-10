# MPX R5 Contributions

## Jake

- Implemented `allocate_memory(size_t)`.
- Used first-fit allocation to find available memory blocks.
- Implemented block splitting and Memory Control Block (MCB) updates.
- Updated the allocated memory list.
- Implemented the `allocate memory` command.
- Added handling for invalid allocation requests and failures.

---

## Tyler

- Implemented `free_memory(void *)`.
- Added functionality to return allocated blocks to the free list.
- Implemented merging adjacent free blocks to reduce fragmentation.
- Implemented the `free memory` command.
- Added handling for invalid addresses and double-free attempts.

---

## Finan

- Reviewed and verified teammates' R5 implementations.
- Tested heap initialization, allocation, deallocation, block splitting, and merging.
- Verified memory reuse and error handling.
- Confirmed the heap could be restored to its original 50,000-byte capacity.
- Updated the MPX version to R5 and corrected command text.
- Organized project documentation.
- Prepared the R5 User Manual, Programmer Manual, and Contributions document.
- Prepared Phase 1 release documentation.

---

## Mawusi

- Implemented the Memory Control Block (MCB) structure.
- Created the free and allocated memory lists.
- Implemented `initialize_heap(size_t)` using `kmalloc()`.
- Implemented helper functions for inserting and removing MCBs.
- Added `initialize_heap(50000)` to `kmain()`.
- Implemented the `show allocated memory` and `show free memory` commands.