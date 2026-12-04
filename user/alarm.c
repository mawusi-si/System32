#include <alarm.h>
#include <mpx/pcb.h>
#include <mpx/rtc.h>
#include <mpx/device.h>
#include <string.h>
#include <sys_req.h>


#define ALARM_MESSAGE_SIZE 100
#define ALARM_PRIORITY 1

struct alarm_data {
    int target_seconds;
    char message[ALARM_MESSAGE_SIZE];
};

static void alarm_print(const char *text)
{
    sys_req(WRITE,COM1, text, strlen(text));
}

/*each process gets its own data on its own stack*/
static void alarm_process(struct alarm_data *data)
{
    for (;;) {
        int hours, minutes, seconds;
        int now;

        rtc_get_time(&hours, &minutes, &seconds);
        now = hours * 3600 + minutes * 60 + seconds;

        if (now >= data->target_seconds) {
            char timestamp[] = "\r\nAlarm at 00:00:00: ";

            timestamp[11] = (char)('0' + hours / 10);
            timestamp[12] = (char)('0' + hours % 10);
            timestamp[14] = (char)('0' + minutes / 10);
            timestamp[15] = (char)('0' + minutes % 10);
            timestamp[17] = (char)('0' + seconds / 10);
            timestamp[18] = (char)('0' + seconds % 10);

            alarm_print(timestamp);
            alarm_print(data->message);
            alarm_print("\r\n\r\nMPX> ");

            /*success exit doesnt return*/
            for(;;) {
                sys_req(EXIT);
            }
        }

        sys_req(IDLE);
    }
}

int alarm_create(const char *args)
{
    int hours, minutes, seconds;
    int target;
    int number;
    int i;
    const char *message;
    size_t message_length;
    struct pcb *p;
    struct alarm_data *data;
    struct context *ctx;
    uintptr_t entry_stack;
    char name[] = "alarm000";

    /*checks length before accessing time chars*/

    if (args == NULL || strlen(args) < 10) {
        alarm_print("Usage: alarm hh:mm:ss <message>\r\n");
        return -1;
    }

    for (i = 0; i < 8; i++) {
        if (i == 2 || i == 5) {
            if (args [i] != ':') {
                alarm_print("Use time format hh:mm:ss.\r\n");
                return -1;
            }
        } else if (args[i] < '0' || args[i] > '9') {
            alarm_print("Use time format hh:mm:ss.\r\n");
            return -1;
        }
    }

    if (args[8] != ' ') {
        alarm_print("Seperate the time and message with a space.\r\n");
        return -1;
    }

    hours = (args[0]  - '0') * 10 + args [1] - '0';
    minutes = (args[3]  - '0') * 10 + args [4] - '0';
    seconds = (args[6]  - '0') * 10 + args [7] - '0';

    if (hours > 23 || minutes > 59 || seconds > 59 ) {
        alarm_print("invalid time. Use hours 00-23 and minutes/seconds 00-59.\r\n");
        return -1;
    }

    message = args + 9;
    while (*message == ' ') {
        message++;
    }

    message_length = strlen(message);
    if (message_length == 0 || message_length >= ALARM_MESSAGE_SIZE) {
        alarm_print("message must contain 1-99 characters.\r\n");
        return -1;
    }

    target = hours * 3600 + minutes * 60 + seconds;

    /* must fit the PCB 8 char limit*/
    for (number = 0; number < 1000; number ++) {
        name[5] = (char)('0' + number / 100);
        name[6] = (char)('0' + (number /10) % 10);
        name[7] = (char)('0' + number % 10);

        if(pcb_find(name) == NULL) {
            break;
        }
    }

    if (number == 1000) {
        alarm_print("No available alarm process names.\r\n");
        return -1;
    }

    p = pcb_setup(name, USER_PROCESS, ALARM_PRIORITY);
    if (p == NULL) {
        alarm_print("Could not create the alarm process.\r\n");
        return -1;
    }

    /* keep alarm data above inital call frame. process's working stack grows away*/
    data = (struct alarm_data *)
        (p->stack + PCB_STACK_SIZE - sizeof(struct alarm_data));

        data->target_seconds = target;
        memcpy(data->message, message, message_length + 1);

    /* simulate C call: return address, and argument.
    align stack as expected at a C funct. entry*/
    entry_stack = (((uintptr_t)data - 8) & ~(uintptr_t)15) -4;
    ((uint32_t *)entry_stack)[0] = 0;
    ((uint32_t *)entry_stack)[1] = (uint32_t)(uintptr_t)data;

    ctx = (struct context *)(entry_stack - sizeof(struct context));
    memset(ctx, 0, sizeof(*ctx));

    ctx->cs = 0x08;
    ctx->ds = 0x10;
    ctx->es = 0x10;
    ctx->fs = 0x10;
    ctx->gs = 0x10;
    ctx->ss = 0x10;
    ctx->ebp = (uint32_t)(uintptr_t)p->stack;
    ctx->esp = (uint32_t)entry_stack;
    ctx->eip = (uint32_t)(uintptr_t)alarm_process;
    ctx->eflags = 0x202;

    p->stack_pointer = (unsigned char *)ctx;
    p->state = READY;
    p->suspended = NOT_SUSPENDED;
    pcb_insert(p);

    alarm_print("Created ");
    alarm_print(name);
    alarm_print(".\r\n");
    return 0;
}
