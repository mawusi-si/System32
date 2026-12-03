#ifndef MPX_PCB_H
#define MPX_PCB_H

#include <stddef.h>
#include <stdint.h>
#include <sys_req.h>

/*Saved registers for a process (R3)
*The order here has to match sys_call_isr.s. The ISR pushes things in the
*opposite order, so the last thing pushed is the first field.
*eip, cs and eflags are pushed by the CPU itself when int 0x60 happens.
*/
struct context{
    /*segment registers, pushed by the ISR*/
    uint32_t ds;
    uint32_t es;
    uint32_t fs;
    uint32_t gs;
    uint32_t ss;

    /*general registers, pushed by pushad*/
    uint32_t edi;
    uint32_t esi;
    uint32_t ebp;
    uint32_t esp;
    uint32_t ebx;
    uint32_t edx;
    uint32_t ecx;
    uint32_t eax;

    /*pushed by the CPU*/
    uint32_t eip;
    uint32_t cs;
    uint32_t eflags;
};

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

struct iocb {
    device dev; 
    op_code op; 
    char *buffer; 
    size_t length; 
    struct pcb *next;
};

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
    struct iocb io; 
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
