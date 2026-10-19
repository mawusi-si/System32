#include <mpx/pcb.h>
#include <sys_req.h>

/*The process that is running right now. NULL means the command handler
*is running (it is not a PCB).
*/
struct pcb *current_process = NULL;

/*Context of the command handler, saved when it calls yield so we can go
*back to it once there is nothing left to run.
*/
static struct context *original_context = NULL;

/*Take the first ready (not suspended) PCB out of the ready queue.
*Returns NULL if the ready queue is empty.
*/
static struct pcb *next_ready(void)
{
    struct pcb *next = pcb_ready_head();

    if (next == NULL){
        return NULL;
    }
    if (pcb_remove(next) != 0){
        return NULL;
    }
    return next;
}

/*Switch to the next PCB. Returns the context that should be loaded.*/
static struct context *dispatch(struct pcb *next)
{
    next->state = RUNNING;
    current_process = next;
    return (struct context *)next->stack_pointer;
}

struct context *sys_call(struct context *ctx)
{
    struct pcb *next;
    struct context *result = ctx;
    int op = (int)ctx->eax;

    /*If no process is running, the command handler made this call*/
    if (current_process == NULL){
        original_context = ctx;
    }

    if (op == IDLE){
        next = next_ready();

        if (next != NULL){
            /*save the current one and put it back in the queue*/
            if (current_process != NULL){
                current_process->stack_pointer = (unsigned char *)ctx;
                current_process->state = READY;
                pcb_insert(current_process);
            }
            result = dispatch(next);
        }
        /*if nothing is ready we just keep running the current one*/
    } else if (op == EXIT){
        if (current_process != NULL){
            /*pcb_free fails until R5 since there is no heap yet, that is ok*/
            pcb_free(current_process);
            current_process = NULL;
        }

        next = next_ready();

        if (next != NULL){
            result = dispatch(next);
        } else {
            current_process = NULL;
            result = original_context;
        }
    } else {
        /*anything else is not handled here, sys_req falls back to polling*/
        ctx->eax = (uint32_t)-1;
        return ctx;
    }

    /*sys_req returns whatever is in eax of the loaded context*/
    result->eax = 0;
    return result;
}
