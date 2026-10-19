#include <mpx/pcb.h>
#include <memory.h>
#include <string.h>

/*Four queues for PCB:
*Ready
*Blocked
*Suspended Ready
*Suspended Blocked
*/

static struct pcb *ready_head = NULL;
static struct pcb *ready_tail = NULL;

static struct pcb *blocked_head = NULL;
static struct pcb *blocked_tail = NULL;

static struct pcb *suspended_ready_head = NULL;
static struct pcb *suspended_ready_tail = NULL;

static struct pcb *suspended_blocked_head = NULL;
static struct pcb *suspended_blocked_tail = NULL;

/*Copy a process name into the PCB*/

static void copy_name(char *destination, const char *source) {
    size_t i = 0;

    while (source[i] != '\0' && i < PCB_NAME_LENGTH -1){
        destination[i] = source[i];
        i++;
    }
    destination[i] = '\0';
}

/*Return the head pointer for the appropriate queue*/

static struct pcb **get_head(struct pcb *p)
{
    if (p->state == BLOCKED){
        if(p->suspended == SUSPENDED){
            return &suspended_blocked_head;
        }
        return &blocked_head;
    }
    
    if (p->state == READY){
        if(p->suspended == SUSPENDED){
            return &suspended_ready_head;
        }
        return &ready_head;
    }
    return NULL;
}

/*Return the tail pointer for the appropriate queue*/

static struct pcb **get_tail(struct pcb *p)
{
     if (p->state == BLOCKED){
        if (p->suspended == SUSPENDED){
            return &suspended_blocked_tail;
        }
        return &blocked_tail;
     }

     if (p->state == READY){
        if (p->suspended == SUSPENDED){
            return &suspended_ready_tail;
        }

        return &ready_tail;
     }
     return NULL;
}

/*Put PCB into a priority- ordered queue
*Priority 0 is the highest
*For equal priorities, the new PCB goes after existing PCBs
*/

static void insert_ready_queue(struct pcb *p,
                               struct pcb **head,
                               struct pcb **tail)
{
struct pcb *current;

if (*head == NULL){
    *head = p;
    *tail = p;
    p->prev = NULL;
    p->next = NULL;
    return;
}

current = *head;

while (current != NULL &&
        current->priority <= p->priority){
        current = current->next;
        }

/*Insert at end*/

if (current == NULL) {
    p->prev = *tail;
    p->next = NULL;
    (*tail)->next = p;
    *tail = p;
    return;
}

/*insert at beginning*/
if (current == *head){
    p->prev = NULL;
    p->next = current;
    current->prev = p;
    *head = p;
    return;
}

/*Insert in middle*/

p->next = current;
p->prev = current->prev;
current->prev->next = p;
current->prev = p;

}

/*Put a PCB at the end of a FIFO queue*/

static void insert_blocked_queue(struct pcb *p,
                                 struct pcb **head,
                                 struct pcb **tail)
{
    p->next = NULL;
    p->prev = *tail;

    if(*tail != NULL){
        (*tail)->next = p;
    }else{
        *head = p;
    }
    *tail = p;
}   


/*Allocate a PCB and its 1024-byte stack*/

struct pcb *pcb_allocate(void)
{
    struct pcb *p;

    p = sys_alloc_mem(sizeof(struct pcb));

    if (p == NULL){
        return NULL;
    }

    /* Initialize PCB before assigning the stack pointer */
    memset(p, 0, sizeof(struct pcb));

    p->stack = sys_alloc_mem(PCB_STACK_SIZE);

    if (p->stack == NULL){
        sys_free_mem(p);
        return NULL;
    }

    /* Initialize stack */
    memset(p->stack, 0, PCB_STACK_SIZE);

    /* Leave room at the top of the stack for the saved context (R3) */
    p->stack_pointer =
        p->stack + PCB_STACK_SIZE - sizeof(struct context);

    p->class = USER_PROCESS;
    p->priority = 0;
    p->state = READY;
    p->suspended = NOT_SUSPENDED;
    p->queued = 0;

    return p;
}

/*Free a PCB and its stack*/

int pcb_free(struct pcb *p)
{
    int stack_result;
    int pcb_result;

    if (p == NULL){
        return -1;
    }

    if (p->queued){
        return -1;
    }

    /* Free both the stack and the PCB struct. We attempt the second free even
     * if the first fails, so a partial failure still releases what it can.
     * sys_free_mem() has no backing allocator until R5 and currently returns
     * -1, so callers must treat that failure as expected for now. */
    stack_result = sys_free_mem(p->stack);
    pcb_result = sys_free_mem(p);

    if (stack_result != 0 || pcb_result != 0){
        return -1;
    }
    return 0;
}

/*Create and initialize a PCB*/

struct pcb *pcb_setup(const char *name, int class, int priority)
{
    struct pcb *p;

    if(name == NULL || name[0] == '\0'){
        return NULL;
    }
    if (strlen(name) >= PCB_NAME_LENGTH){
        return NULL;
    }
    if (class != USER_PROCESS && class != SYSTEM_PROCESS){
        return NULL;
    }

    if (priority < 0 || priority > 9){
        return NULL;
    }
    if (pcb_find(name) != NULL){
        return NULL;
    }
    p = pcb_allocate();

    if (p == NULL){
        return NULL;
    }

    copy_name(p->name, name);

    p->class = class;
    p->priority = priority;
    p->state = READY;
    p->suspended = NOT_SUSPENDED;

    return p;
}

/*Find a PCB by name*/

struct pcb *pcb_find(const char *name)
{
    struct pcb *current;
    struct pcb *queues[4];
    int i;

    if (name == NULL){
        return NULL;
    }

    queues[0] = ready_head;
    queues[1] = blocked_head;
    queues[2] = suspended_ready_head;
    queues[3] = suspended_blocked_head;

    for (i = 0; i < 4; i++){
        current = queues[i];

        while (current != NULL){
            if (strcmp(current->name, name) == 0){
                return current;
            }
            current = current->next;
        }

    }
    return NULL;
}

/*Insert a PCB into the correct queue*/

void pcb_insert(struct pcb *p)
{
    struct pcb **head;
    struct pcb **tail;

    if (p == NULL || p->queued) {
        return;
    }

    head = get_head(p);
    tail = get_tail(p);

    if (head == NULL || tail == NULL){
        return;
    }

    if (p->state == BLOCKED){
        insert_blocked_queue(p, head, tail);
    } else {
        insert_ready_queue(p, head, tail);
    }

    p->queued = 1;
}

/*Remove a PCB from its current queue*/

int pcb_remove(struct pcb *p)
{
    struct pcb **head;
    struct pcb **tail;
    struct pcb *current;

    if (p == NULL || !p->queued){
        return -1;
    }
    head = get_head(p);
    tail = get_tail(p);

    if (head == NULL || tail == NULL){
        return -1;
    }
    current = *head;

    while (current != NULL && current != p){
        current = current->next;
    }
    if (current == NULL){
        return -1;
    }
    if (current->prev !=NULL){
        current->prev->next = current->next;
    }else{
        *head = current->next;
    }
    if (current->next != NULL){
        current->next->prev = current->prev;
    }else{
        *tail = current->prev;
    }

    p->next = NULL;
    p->prev = NULL;
    p->queued = 0;

    return 0;
}

struct pcb *pcb_ready_head(void)
{
    return ready_head;
}

struct pcb *pcb_blocked_head(void)
{
    return blocked_head;
}

struct pcb *pcb_suspended_ready_head(void)
{
    return suspended_ready_head;
}

struct pcb *pcb_suspended_blocked_head(void)
{
    return suspended_blocked_head;
}
