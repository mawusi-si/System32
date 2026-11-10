#include <mpx/heap.h>
#include <mpx/vm.h>

static struct mcb *free_head = NULL;
static struct mcb *free_tail = NULL;
static struct mcb *allocated_head = NULL;
static struct mcb *allocated_tail = NULL;

/* Insert a block into a list, sorted by start address (low to high). */
void mcb_insert(struct mcb **head, struct mcb **tail, struct mcb *block)
{
	struct mcb *current;

	if (head == NULL || tail == NULL || block == NULL) {
		return;
	}

	block->next = NULL;
	block->prev = NULL;

	if (*head == NULL) {
		*head = block;
		*tail = block;
		return;
	}

	current = *head;
	while (current != NULL && current->start < block->start) {
		current = current->next;
	}

	if (current == NULL) {
		block->prev = *tail;
		(*tail)->next = block;
		*tail = block;
		return;
	}

	block->next = current;
	block->prev = current->prev;
	current->prev = block;
	if (block->prev == NULL) {
		*head = block;
	} else {
		block->prev->next = block;
	}
}

/* Take a block out of a list. Does not free any memory. */
int mcb_remove(struct mcb **head, struct mcb **tail, struct mcb *block)
{
	if (head == NULL || tail == NULL || block == NULL) {
		return -1;
	}

	if (block->prev != NULL) {
		block->prev->next = block->next;
	} else {
		if (*head != block) {
			return -1;
		}
		*head = block->next;
	}

	if (block->next != NULL) {
		block->next->prev = block->prev;
	} else {
		if (*tail != block) {
			return -1;
		}
		*tail = block->prev;
	}

	block->next = NULL;
	block->prev = NULL;
	return 0;
}

struct mcb *mcb_free_head(void)
{
	return free_head;
}

struct mcb *mcb_allocated_head(void)
{
	return allocated_head;
}

int free_memory(void *address)
{
	struct mcb *block = allocated_head;
	struct mcb *neighbor;

	if (address == NULL) {
		return -1;
	}

	//search known blocks rather than deferencing an untrusted address
	while (block != NULL && block->start != address) {
		block = block->next;
	}

	if (block == NULL || mcb_remove(&allocated_head, &allocated_tail, block) != 0) {
		return -1;
	}

	mcb_insert(&free_head, &free_tail, block);

	neighbor = block->prev;
	if (neighbor != NULL && (char *)neighbor->start + neighbor->size == (char *) block) {
		mcb_remove(&free_head, &free_tail, block);
		neighbor-> size += sizeof(struct mcb) + block->size;
		block = neighbor;
	}

	neighbor = block->next;
	if (neighbor != NULL && (char *)block->start + block->size == (char *)neighbor) {
		mcb_remove(&free_head, &free_tail, neighbor);
		block->size += sizeof(struct mcb) + neighbor->size;
	}

	return 0;
}

void initialize_heap(size_t size)
{
	struct mcb *block;

	free_head = NULL;
	free_tail = NULL;
	allocated_head = NULL;
	allocated_tail = NULL;

	if (size == 0) {
		return;
	}

	/* size is the usable heap, so also allocate room for the first MCB */
	block = (struct mcb *)kmalloc(size + sizeof(struct mcb), 0, NULL);
	if (block == NULL) {
		return;
	}

	block->start = (void *)(block + 1);
	block->size = size;
	block->next = NULL;
	block->prev = NULL;
	mcb_insert(&free_head, &free_tail, block);
}

/*
*allocate memory using first-fit
*
*Returns:
*	Pointer to usable memory on success
*	NULL on failure
*/

void *allocate_memory(size_t size)
{
	struct mcb *current;
	struct mcb *remaining;
	size_t requested;

	if (size == 0){
		return NULL;
	}

	if (size > (size_t)-1 - 7){
		return NULL;
	}

	requested = (size + 7) & ~(size_t)7;

	current = free_head;

	while (current != NULL){
		if (current->size >= requested){
			break;
		}

		current = current->next;
	}

	if (current == NULL){
		return NULL;
	}

	if (current->size -requested > sizeof(struct mcb)){
		remaining = (struct mcb *)
			((unsigned char *) current->start + requested);

		remaining->start = (void *)(remaining +1);
		remaining->size =
			current->size - requested - sizeof(struct mcb);
		
		remaining->next = NULL;
		remaining->prev = NULL;

		mcb_remove(&free_head, &free_tail, current);

		current->size = requested;

		mcb_insert(&free_head, &free_tail, remaining);
	} else {
		mcb_remove(&free_head, &free_tail, current);
	}

	mcb_insert(&allocated_head, &allocated_tail, current);

	return current->start;
}
