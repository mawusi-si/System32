#ifndef MPX_HEAP_H
#define MPX_HEAP_H

#include <stddef.h>

/* Memory Control Block. Each memory block starts with one of these.
 * start is the first usable byte after this MCB, and size is the usable
 * size (not counting the MCB itself).
 */
struct mcb {
	void *start;
	size_t size;
	struct mcb *next;
	struct mcb *prev;
};

void initialize_heap(size_t size);
/* return 0 on success, -1 unless address is an allocated block start. */
int free_memory(void *address);
void mcb_insert(struct mcb **head, struct mcb **tail, struct mcb *block);
int mcb_remove(struct mcb **head, struct mcb **tail, struct mcb *block);
struct mcb *mcb_free_head(void);
struct mcb *mcb_allocated_head(void);
void *allocate_memory(size_t size);

#endif
