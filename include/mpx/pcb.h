#ifndef MPX_PCB_H
#define MPX_PCB_H

#include <stddef.h>

/*Process class*/
#define USER_PROCESS 0
#define SYSTEM_PROCESS 1

/*Execution state*/
#define READY 0
#define RUNNING 1
#define BLOCKED 2

/*Dispatching state*/
#define NOT_SUSPENDED 0
#define SUSPENDED 1

#define PCB_NAME_LENGTH 9
#define PCB_STACK_SIZE 1024

struct pcb{
    char name[PCB_NAME_LENGTH];

    int class;
    int priority;

    int state;
    int suspended;

    unsigned char *stack;
    unsigned char *stack_pointer;

    struct pcb *prev;
    struct pcb *next;

    int queued;
};

/*PCB operations*/
struct pcb *pcb_allocate(void);
int pcb_free(struct pcb *pcb);
struct pcb *pcb_setup(const char *name, int class, int priority);
struct pcb *pcb_find(const char *name);
void pcb_insert(struct pcb *pcb);
int pcb_remove(struct pcb *pcb);

struct pcb *pcb_ready_head(void);
struct pcb *pcb_blocked_head(void);
struct pcb *pcb_suspended_ready_head(void);
struct pcb *pcb_suspended_blocked_head(void);
#endif
