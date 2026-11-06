# Mawusi added R5

Stage 1 of R5 (heap setup).

I added the Memory Control Block (MCB). Each one stores the start address of the usable memory, the size (not counting the MCB itself), and next/prev pointers so we can keep them in a list.

There are two lists: one for free memory and one for allocated memory. I wrote insert and remove helpers for those lists. Insert puts blocks in order by address so it's easier to merge them later.

`initialize_heap(size)` grabs one big chunk with `kmalloc`, makes an MCB for it, and puts that block on the free list. The allocated list starts empty. I called `initialize_heap(50000)` from `kmain()` when MPX modules get set up.

I also added two commands:
- `show free memory` — prints each free block's start address (hex) and size (decimal)
- `show allocated memory` — same thing for allocated blocks

Right now the free list should show one 50000 byte block, and the allocated list should be empty until we start allocating.
