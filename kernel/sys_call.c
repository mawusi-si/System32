#include <mpx/pcb.h>
#include <sys_req.h>
#include <mpx/serial.h>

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

    for (size_t i = 0; i < sizeof(serial_dcb) / sizeof(serial_dcb[0]); ++i) {
        struct dcb *port = &serial_dcb[i];

        for (int direction = 0; direction < 2; direction++) {
            int flag = direction == 0 ? SERIAL_READING : SERIAL_WRITING;

            while (port->io_head[direction] != NULL &&
                   !(port->status & flag)) {

                struct pcb *owner = port->io_head[direction];
                struct iocb *io = &owner->io;
                int count;

                if (port->event & flag) {
                    count = (int)((io->op == READ)
                        ? port->in_count : port->out_count);
                    port->event &= ~flag;
                } else {
                    count = (io->op == READ)
                        ? serial_read(io->dev, io->buffer, io->length)
                        : serial_write(io->dev, io->buffer, io->length);

                    if (count == 0) {
                        if (port->event & flag) {
                            continue;
                        }
                        break;
                    }
                }

                port->io_head[direction] = io->next;

                if (port->io_head[direction] == NULL) {
                    port->io_tail[direction] = NULL;
                }

                io->next = NULL;
                io->buffer = NULL;

                struct context *saved =
                    (struct context *)owner->stack_pointer;

                saved->eax = (uint32_t)count;

                pcb_remove(owner);
                owner->state = READY;
                pcb_insert(owner);
            }
        }
    }

    if (op == IDLE){
        ctx->eax = 0; /*tell processes called IDLE it yielded successfully*/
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
    } else if (op == READ || op == WRITE) {
        device dev = (device)ctx->ebx;
        int index = serial_devno(dev);
        char *buffer = (char *)ctx->ecx;
        size_t length = (size_t)ctx->edx;

        if (current_process == NULL || index < 0 || !serial_dcb[index].open) {
            ctx->eax = (uint32_t)((op == READ) ? -301 : -401);
            return ctx;
        }
        if (buffer == NULL) {
            ctx->eax = (uint32_t)((op == READ) ? -302 : -402);
            return ctx;
        }
        if (length == 0) {
            ctx->eax = (uint32_t)((op == READ) ? -303 : -403);
            return ctx;
        }
        next = next_ready();
        if (next == NULL) {
            /*keep caller running if there isnt process to swap to*/
            ctx->eax = (uint32_t)((op == READ) ? -304 : -404);
            return ctx;
        }

        struct dcb *port = &serial_dcb[index];
        struct pcb *caller = current_process;
        int direction = op == READ ? 0 : 1;

        /*save request so kernel can use it afer switching processes*/
        caller->io.dev = dev;
        caller->io.op = (op_code)op;
        caller->io.buffer = buffer;
        caller->io.length = length;
        caller->io.next = NULL;

        /*add caller to the end of ports I/O queue*/
        if (port->io_tail[direction] == NULL) {
            int start_result = (op == READ) 
                ? serial_read(dev,buffer, length)
                : serial_write(dev,buffer, length);

        if (start_result != 0) {
            pcb_insert(next);
            ctx->eax = (uint32_t)start_result;
            return ctx;
        }
        port->io_head[direction] = caller;
    } else {
        port->io_tail[direction]->io.next = caller;
    }
    port->io_tail[direction] = caller;
    

        /*save caller registers and swap to next ready process*/
        caller->stack_pointer = (unsigned char *)ctx;
        caller->state = BLOCKED;
        pcb_insert(caller);
        return dispatch(next);
    } else {
        ctx->eax = (uint32_t)INVALID_OPERATION;
        return ctx;
    }

    return result;
}
