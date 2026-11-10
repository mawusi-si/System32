#include <mpx/device.h>
#include <mpx/rtc.h>
#include <mpx/pcb.h>
#include <mpx/heap.h>
#include <string.h>
#include <sys_req.h>
#include <processes.h>
#include <alarm.h>

#include "command_handler.h"

extern struct pcb *current_process;

#define VERSION "R4 1.0"
#define LINE_MAX 100



static void print(const char *s)
{
	sys_req(WRITE, COM1, s, strlen(s));
}

/* Write `value` as two zero-padded digits into buf[0] and buf[1]. */
static void put_two_digits(char *buf, int value)
{
	buf[0] = (char)('0' + (value / 10) % 10);
	buf[1] = (char)('0' + value % 10);
}
/**
 * If `line` starts with the whole word in `prefix`, return a
 * pointer to whatever follows it with leading blanks removed. Otherwise
 * return a null pointer. "get time" matches "get time" and "get time  x",
 * but not "get timex".
 */
static const char *match(const char *line, const char *prefix)
{
	size_t i = 0;

	while (prefix[i] != '\0') {
		if (line[i] != prefix[i]) {
			return 0;
		}
		i++;
	}
	if (line[i] != '\0' && line[i] != ' ') {
		return 0;
	}
	while (line[i] == ' ') {
		i++;
	}
	return line + i;
}

/*
 * Pull exactly `n` non-negative integers out of `s`, treating any run of
 * non-digits as a separator, so "14:30:00", "14 30 00" and "14/30/00" all
 * parse the same way. Returns 1 on success, 0 if the count was wrong.
 */
static int parse_numbers(const char *s, int *out, int n)
{
	int found = 0;

	while (*s != '\0') {
		if (*s >= '0' && *s <= '9') {
			int value = 0;
			while (*s >= '0' && *s <= '9') {
				value = (value * 10) + (*s - '0');
				s++;
			}
			if (found == n) {
				return 0;	/* too many numbers given */
			}
			out[found] = value;
			found++;
		} else {
			s++;
		}
	}
	return found == n;
}

static int parse_one_number(const char *s, int *value)
{
	int number = 0;
	int found = 0;

	while (*s == ' '){
		s++;
	}
	while (*s >= '0' && *s <= '9'){
		/* stop big numbers from overflowing, priority is only 0-9 anyway */
		if (found >= 2){
			return 0;
		}
		number = number * 10 + (*s - '0');
		s++;
		found++;
	}
	while (*s == ' '){
		s++;
	}
	if (*s != '\0'){
		return 0;
	}
	if (!found){
		return 0;
	}
	*value = number;
	return 1;
}

static int parse_memory_size(const char *args, size_t *size)
{
	size_t value = 0;
	size_t digit;
	int found = 0;

	while (*args == ' '){
		args++;
	}

	while (*args >= '0' && *args <= '9'){
		digit = (size_t)(*args - '0');

		if (value > ((size_t)-1 - digit) / 10){
			return 0;
		}

		value = value * 10 + digit;
		found = 1;
		args++;
	}

	while (*args == ' '){
		args++;
	}

	if (!found || *args != '\0' || value == 0){
		return 0;
	}

	*size = value;
	return 1;
}

static int is_leap_year(int full_year)
{
	if (full_year % 400 == 0) {
		return 1;
	}
	if (full_year % 100 == 0) {
		return 0;
	}
	return full_year % 4 == 0;
}

/* `year` is the two digit year the RTC stores, so 26 means 2026. */
static int days_in_month(int month, int year)
{
	static const int days[12] = {
		31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
	};

	if (month == 2 && is_leap_year(2000 + year)) {
		return 29;
	}
	return days[month - 1];
}

/* Commands*/

static void cmd_version(void)
{
	print("MPX version " VERSION "\r\n");
	print("Compiled " __DATE__ " at " __TIME__ "\r\n");
}

static void cmd_get_time(void)
{
	char out[] = "The current time is 00:00:00\r\n";
	int hours, minutes, seconds;

	rtc_get_time(&hours, &minutes, &seconds);
	put_two_digits(out + 20, hours);
	put_two_digits(out + 23, minutes);
	put_two_digits(out + 26, seconds);
	print(out);
}

static void cmd_get_date(void)
{
	char out[] = "The current date is 00/00/2000\r\n";
	int month, day, year;

	rtc_get_date(&month, &day, &year);
	put_two_digits(out + 20, month);
	put_two_digits(out + 23, day);
	put_two_digits(out + 28, year);
	print(out);
}

static void cmd_set_time(const char *args)
{
	int t[3];

	if (!parse_numbers(args, t, 3)) {
		print("Usage: set time hh:mm:ss   (24 hour clock)\r\n");
		return;
	}
	if (t[0] < 0 || t[0] > 23) {
		print("Error: hours must be between 0 and 23.\r\n");
		return;
	}
	if (t[1] < 0 || t[1] > 59) {
		print("Error: minutes must be between 0 and 59.\r\n");
		return;
	}
	if (t[2] < 0 || t[2] > 59) {
		print("Error: seconds must be between 0 and 59.\r\n");
		return;
	}

	rtc_set_time(t[0], t[1], t[2]);
	cmd_get_time();
}

static void cmd_set_date(const char *args)
{
	int d[3];

	if (!parse_numbers(args, d, 3)) {
		print("Usage: set date mm/dd/yy\r\n");
		return;
	}
	if (d[0] < 1 || d[0] > 12) {
		print("Error: month must be between 1 and 12.\r\n");
		return;
	}
	if (d[2] < 0 || d[2] > 99) {
		print("Error: year must be a two digit value between 0 and 99.\r\n");
		return;
	}
	if (d[1] < 1 || d[1] > days_in_month(d[0], d[2])) {
		print("Error: that day does not exist in the month given.\r\n");
		return;
	}

	rtc_set_date(d[0], d[1], d[2]);
	cmd_get_date();
}



static void print_int(int value)
{
	char buffer[12];
	int i = 0;
	int j;

	if (value == 0){
		print("0");
		return;
	}
	if (value < 0) {
		print("-");
		value = -value;
	}
	while (value > 0){
		buffer[i++] = (char)('0' + (value % 10));
		value /= 10;
	}
	for (j = i - 1; j >= 0; j--){
		char c[2];

		c[0] = buffer[j];
		c[1] = '\0';

		print(c);
	}
}

static const char *class_name(int class)
{
	if (class == SYSTEM_PROCESS){
		return "System";
	}
	return "User";
}

static const char *state_name(int state)
{
	if(state == READY) {
		return "Ready";
	}
	if (state == RUNNING){
		return "Running";
	}
	if (state == BLOCKED){
		return "Blocked";
	}
	return "Unknown";
}

static void show_pcb(struct pcb *p)
{
	if (p == NULL){
		return;
	}

	print("Name: ");
	print(p->name);
	print ("\r\n");

	print("Class: ");
	print(class_name(p->class));
	print("\r\n");

	print("State: ");
	print(state_name(p->state));
	print("\r\n");

    print("Suspended: ");

	if (p->suspended == SUSPENDED){
		print("Yes");
	}else{
		print("No");
	}
	print("\r\n");

	print("Priority: ");
	print_int(p->priority);
	print("\r\n\r\n");
}

/* Read the name part of args into name. Returns 1 if ok, 0 if the
 * name is empty or longer than 8 characters. Moves args past the name. */
static int read_name(const char **args, char *name)
{
	size_t i = 0;
	const char *a = *args;

	while (*a == ' '){
		a++;
	}
	while (*a != '\0' && *a != ' '){
		if (i >= PCB_NAME_LENGTH - 1){
			return 0;
		}
		name[i++] = *a++;
	}
	name[i] = '\0';
	*args = a;
	return i > 0;
}

/* Find the PCB named in args. Prints the usage message if no name was
 * given, or an error if it isn't found. Returns NULL in both cases. */
static struct pcb *find_from_args(const char *args, const char *usage)
{
	char name[PCB_NAME_LENGTH];
	struct pcb *p;

	while (*args == ' '){
		args++;
	}
	if (*args == '\0'){
		print(usage);
		return NULL;
	}
	if (!read_name(&args, name)){
		print("Error: name must be 1-8 characters.\r\n");
		return NULL;
	}
	while (*args == ' '){
		args++;
	}
	if (*args != '\0'){
		print(usage);
		return NULL;
	}
	p = pcb_find(name);
	if (p == NULL){
		print("Error: process not found.\r\n");
	}
	return p;
}

static void cmd_delete(const char *args)
{
	struct pcb *p;

	while (*args == ' '){
		args++;
	}
	if (*args == '\0'){
		print("Usage: delete <name>\r\n");
		return;
	}
	p = pcb_find(args);

	if (p == NULL){
		print("Error: process not found.\r\n");
		return;
	}
	if (p->class == SYSTEM_PROCESS){
		print("Error: system processes cannot be deleted.\r\n");
		return;
	}
	if (pcb_remove(p) != 0) {
		print("Error: could not remove PCB from its queue.\r\n");
		return;
	}
	/* The PCB is now out of every queue, so the process is deleted. Memory
	 * reclamation depends on sys_free_mem(), which has no heap until R5, so a
	 * free failure is a non-fatal leak for now rather than a user error. */
	pcb_free(p);
	print("PCB deleted successfully.\r\n");
}


static void cmd_block(const char *args)
{
	struct pcb *p;

	p = find_from_args(args, "Usage: block <name>\r\n");

	if (p == NULL){
		return;
	}
	if (p->class == SYSTEM_PROCESS){
        print("Error: system process cannot be blocked.\r\n");
        return;
}

if (p->state == BLOCKED){
        print("Error: process is already blocked.\r\n");
        return;
}

if (pcb_remove(p) != 0) {
        print("Error: could not remove PCB from its queue.\r\n");
        return;
}
	p->state = BLOCKED;

	pcb_insert(p);

	print("PCB blocked successfully.\r\n");
}


static void cmd_unblock(const char *args)
{
	struct pcb *p;

	p = find_from_args(args, "Usage: unblock <name>\r\n");

	if (p == NULL){
		return;
	}
	if (p->state != BLOCKED){
		print("Error: process is not blocked.\r\n");
		return;
	}
	if (pcb_remove(p) != 0){
		print("Error: could not remove PCB from its queue.\r\n");
		return;
	}
	p->state = READY;

	pcb_insert(p);

	print("PCB unblocked successfully.\r\n");
}


static void cmd_suspend(const char *args)
{
	struct pcb *p;

	p = find_from_args(args, "Usage: suspend <name>\r\n");

	if (p == NULL){
		return;
	}
	if (p->class == SYSTEM_PROCESS){
		print("Error: system processes cannot be suspended.\r\n");
		return;
	}
	if (p->suspended == SUSPENDED){
		print("Error: process is already suspended.\r\n");
		return;
	}
	if (pcb_remove(p) != 0){
		print("Error: could not remove PCB from its queue.\r\n");
		return;
	}
	p->suspended = SUSPENDED;

	pcb_insert(p);

	print("PCB suspended successfully.\r\n");
}


static void cmd_resume(const char *args)
{
	struct pcb *p;

	p = find_from_args(args, "Usage: resume <name>\r\n");

	if (p == NULL){
		return;
	}
	if (p->suspended != SUSPENDED){
		print("Error: process is not suspended.\r\n");
		return;
	}
	if (pcb_remove(p) != 0){
		print("Error: could not remove PCB from its queue.\r\n");
		return;
	}
	p->suspended = NOT_SUSPENDED;

	pcb_insert(p);

	print("PCB resumed successfully.\r\n");
}


static void cmd_set_priority(const char *args)
{
	char name[PCB_NAME_LENGTH];
	int priority;
	struct pcb *p;

	while (*args == ' '){
		args++;
	}
	if (*args == '\0'){
		print("Usage: set priority <name> <priority>\r\n");
		return;
	}
	if (!read_name(&args, name)){
		print("Error: name must be 1-8 characters.\r\n");
		return;
	}

	while (*args == ' '){
		args++;
	}
	if (!parse_one_number(args, &priority)){
		print("Usage: set priority <name> <priority>\r\n");
		return;
	}
	if (priority < 0 || priority > 9){
		print("Error: priority must be between 0 and 9.\r\n");
		return;
	}
	p = pcb_find(name);

	if (p == NULL){
		print("Error: process not found.\r\n");
		return;
	}
	if (p->class == SYSTEM_PROCESS){
		print("Error: system process priority cannot be changed.\r\n");
		return;
	}
	/* Only the ready queues are sorted by priority. Blocked queues are
	 * FIFO, so a blocked PCB keeps its spot and we just change the number. */
	if (p->priority != priority && p->state == READY){
		if(pcb_remove(p) != 0){
			print("Error: could not remove PCB from its queue.\r\n");
			return;
		}
		p->priority = priority;
		pcb_insert(p);
	} else {
		p->priority = priority;
	}

	print("PCB priority changed successfully.\r\n");
}


static void cmd_show_pcb(const char *args)
{
	struct pcb *p;

	p = find_from_args(args, "Usage: show pcb <name>\r\n");

	if (p == NULL){
		return;
	}
	show_pcb(p);
}

/* Display a named PCB queue, including empty queues. */
static void show_queue(const char *title, struct pcb *current)
{
    print("\r\n========== ");
    print(title);
    print(" ==========\r\n");

    if (current == NULL){
        print("No processes.\r\n");
        return;
    }

    while (current != NULL){
        show_pcb(current);
        current = current->next;
    }
}

static void cmd_show_ready(void)
{
    show_queue("READY QUEUE", pcb_ready_head());
    show_queue("SUSPENDED READY QUEUE", pcb_suspended_ready_head());
}

static void cmd_show_blocked(void)
{
    show_queue("BLOCKED QUEUE", pcb_blocked_head());
    show_queue("SUSPENDED BLOCKED QUEUE", pcb_suspended_blocked_head());
}

static void cmd_show_all(void)
{
    print("\r\n========== RUNNING PROCESS ==========\r\n");

    if (current_process != NULL){
        show_pcb(current_process);
    }else{
        print("No running PCB.\r\n");
    }

    show_queue("READY QUEUE", pcb_ready_head());
    show_queue("BLOCKED QUEUE", pcb_blocked_head());
    show_queue("SUSPENDED READY QUEUE", pcb_suspended_ready_head());
    show_queue("SUSPENDED BLOCKED QUEUE", pcb_suspended_blocked_head());
}

/* R3 commands */

#define R3_PRIORITY 1

static const char *r3_names[5] = {"proc1", "proc2", "proc3", "proc4", "proc5"};
static void (*r3_funcs[5])(void) = {proc1, proc2, proc3, proc4, proc5};

/* Make a PCB for one of the test processes and set up its context at the
 * top of its stack. Returns 0 if it worked. */
static int load_process(const char *name, void (*func)(void), int suspended)
{
	struct pcb *p;
	struct context *ctx;

	if (pcb_find(name) != NULL){
		print("Error: ");
		print(name);
		print(" is already loaded.\r\n");
		return -1;
	}
	p = pcb_setup(name, USER_PROCESS, R3_PRIORITY);
	if (p == NULL){
		print("Error: could not create PCB for ");
		print(name);
		print(".\r\n");
		return -1;
	}

	ctx = (struct context *)p->stack_pointer;
	memset(ctx, 0, sizeof(struct context));
	ctx->cs = 0x08;
	ctx->ds = 0x10;
	ctx->es = 0x10;
	ctx->fs = 0x10;
	ctx->gs = 0x10;
	ctx->ss = 0x10;
	ctx->ebp = (uint32_t)p->stack;
	ctx->esp = (uint32_t)(p->stack + PCB_STACK_SIZE);
	ctx->eip = (uint32_t)func;
	ctx->eflags = 0x0202;

	if (suspended){
		p->suspended = SUSPENDED;
	}
	pcb_insert(p);
	return 0;
}




static void print_hex(void *addr)
{
	unsigned int value = (unsigned int)(unsigned long)addr;
	const char *digits = "0123456789ABCDEF";
	char out[11];
	int i;

	out[0] = '0';
	out[1] = 'x';
	for (i = 7; i >= 0; i--) {
		out[2 + (7 - i)] = digits[(value >> (i * 4)) & 0xF];
	}
	out[10] = '\0';
	print(out);
}

static void show_mcb(struct mcb *block)
{
	print("Start address: ");
	print_hex(block->start);
	print("\r\n");
	print("Size: ");
	print_int((int)block->size);
	print("\r\n\r\n");
}

static void cmd_show_allocated(void)
{
	struct mcb *current = mcb_allocated_head();

	while (current != NULL) {
		show_mcb(current);
		current = current->next;
	}
}

static void cmd_show_free(void)
{
	struct mcb *current = mcb_free_head();

	while (current != NULL) {
		show_mcb(current);
		current = current->next;
	}
}

static void cmd_allocate_memory(const char *args)
{
	size_t size;
	void *address;

	if (!parse_memory_size(args, &size)){
		print("Error: invalid memory size. \r\n");
		print("Usage: allocare memory <size>\r\n");
		return;
	}

	address = allocate_memory(size);

	if (address == NULL){
		print("Error: memory allocation failed.\r\n");
		return;
	}

	print("Memory allocated successfully.\r\n");
	print("Address: ");
	print_hex(address);
	print("\r\n");
}

static void cmd_free_memory(const char *args)
{
	unsigned int address = 0;
	int digits = 0;

	if (args[0] == '0' && (args[1] == 'x' || args[1] == 'X')) {
		args += 2;
	}

	while (*args != '\0' && *args != ' ') {
		unsigned int digit;
		char c = *args;

		if(c >= '0' && c <= '9') {
			digit = (unsigned int)(c - '0');
		} else if (c >= 'a' && c <= 'f') {
			digit = (unsigned int)(c - 'a' + 10);
		} else if (c >= 'A' && c <= 'F') {
			digit = (unsigned int)(c - 'A' + 10);
		} else {
			break;
		}

	if (++digits > 8) {
		break;
	}

	address = address * 16 + digit;
	args++;
	}

	while (*args == ' ') {
		args++;
	}

	if (digits == 0 || digits > 8 || *args != '\0') {
		print("Usage: free memory <hex-address>     "
			 "(example: free memory 0x00100000)\r\n");
			return;
		}

	if (free_memory((void *)(unsigned long)address) != 0) {
		print("Error: address is not the start of an allocated block.\r\n");
		return;
	}

	print("Memory freed successfully.\r\n");
}

static void cmd_loadr3(int suspended)
{
	int i;
	int loaded = 0;

	for (i = 0; i < 5; i++){
		if (load_process(r3_names[i], r3_funcs[i], suspended) == 0){
			loaded++;
		}
	}
	print_int(loaded);
	if (suspended){
		print(" R3 process(es) loaded as suspended.\r\n");
	} else {
		print(" R3 process(es) loaded.\r\n");
	}
}

static void cmd_load(const char *args)
{
	char name[PCB_NAME_LENGTH];
	int i;

	while (*args == ' '){
		args++;
	}
	if (*args == '\0'){
		print("Usage: load <name>   (proc1 to proc5)\r\n");
		return;
	}
	if (read_name(&args, name)){
		for (i = 0; i < 5; i++){
			if (strcmp(name, r3_names[i]) == 0){
				if (load_process(r3_names[i], r3_funcs[i], 0) == 0){
					print(name);
					print(" loaded.\r\n");
				}
				return;
			}
		}
	}
	print("Error: not a test process. Use proc1 to proc5.\r\n");
}

static void cmd_resume_all(void)
{
	int count = 0;
	struct pcb *p;

	/* keep taking the head of the suspended queues until they are empty */
	while ((p = pcb_suspended_ready_head()) != NULL){
		if (pcb_remove(p) != 0){
			break;
		}
		p->suspended = NOT_SUSPENDED;
		pcb_insert(p);
		count++;
	}
	while ((p = pcb_suspended_blocked_head()) != NULL){
		if (pcb_remove(p) != 0){
			break;
		}
		p->suspended = NOT_SUSPENDED;
		pcb_insert(p);
		count++;
	}
	print_int(count);
	print(" PCB(s) resumed.\r\n");
}

static void cmd_help(const char *args)
{
        if (match(args, "version")) {
                print("version - Print the MPX version and the date it was built.\r\n"
                      "Usage: version\r\n");
			  } else if (match(args, "alarm")) {
				    print("alarm - Display a message at or after a specified time.\r\n"
					    "Usage: alarm hh:mm:ss <message>\r\n"
					    "Uses a 24-hour clock: earlier times are already due today.\r\n");
        } else if (match(args, "loadr3")) {
                print("loadr3 - Load the 5 R3 test processes (proc1-proc5) as ready.\r\n"
                      "Usage: loadr3 [suspended]\r\n"
					  "Ready processes run automatically between command prompts.\r\n"
                      "Add \"suspended\" to load them ready but suspended.\r\n");
        } else if (match(args, "load")) {
                print("load - Load one R3 test process as ready.\r\n"
                      "Usage: load <name>   (proc1 to proc5)\r\n");
        } else if (match(args, "resume all")) {
                print("resume all - Resume every suspended PCB.\r\n"
                      "Usage: resume all\r\n");
        } else if (match(args, "delete")) {
            print("delete - Delete a user PCB.\r\n"
                  "Usage: delete <name>\r\n");
    } else if (match(args, "block")) {
            print("block - Move a user PCB to the blocked state.\r\n"
                  "Usage: block <name>\r\n");
    } else if (match(args, "unblock")) {
            print("unblock - Move a blocked PCB to the ready state.\r\n"
                  "Usage: unblock <name>\r\n");
    } else if (match(args, "suspend")) {
            print("suspend - Suspend a user PCB.\r\n"
                  "Usage: suspend <name>\r\n");
    } else if (match(args, "resume")) {
            print("resume - Resume a suspended PCB.\r\n"
                  "Usage: resume <name>\r\n");
    } else if (match(args, "set priority")) {
            print("set priority - Change a user PCB priority.\r\n"
                  "Usage: set priority <name> <priority>\r\n"
                  "Priority must be between 0 and 9.\r\n");
    } else if (match(args, "show pcb")) {
            print("show pcb - Display information about one PCB.\r\n"
                  "Usage: show pcb <name>\r\n");
    } else if (match(args, "show ready")) {
            print("show ready - Display all PCBs in the ready state.\r\n"
                  "Usage: show ready\r\n");
    } else if (match(args, "show blocked")) {
            print("show blocked - Display all PCBs in the blocked state.\r\n"
                  "Usage: show blocked\r\n");
    } else if (match(args, "show all")) {
            print("show all - Display all PCBs.\r\n"
                  "Usage: show all\r\n");
    } else if (match(args, "show allocated memory")) {
            print("show allocated memory - Show each allocated heap block.\r\n"
                  "Usage: show allocated memory\r\n");
	} else if (match(args, "free memory")) {
		print("free memory - Free an allocated block and merge adjacent free blocks.\r\n"
		    "Usage: free memory <hex-address>\r\n");
    } else if (match(args, "show free memory")) {
            print("show free memory - Show each free heap block.\r\n"
                  "Usage: show free memory\r\n");
	} else if (match(args, "get time")) {
		print("get time - Read the current time from the real time clock.\r\n"
		 	"Usage: get time\r\n");
	} else if (match(args, "set time")) {
		print("set time - Write a new time to the real time clock.\r\n"
		      "Usage: set time hh:mm:ss   (24 hour clock)\r\n"
		      "Example: set time 14:30:00\r\n");
	} else if (match(args, "get date")) {
		print("get date - Read the current date from the real time clock.\r\n"
		      "Usage: get date\r\n");
	} else if (match(args, "set date")) {
		print("set date - Write a new date to the real time clock.\r\n"
		      "Usage: set date mm/dd/yy\r\n"
		      "Example: set date 09/04/26\r\n");
	} else if (match(args, "shutdown")) {
		print("shutdown - Ask for confirmation and then halt MPX.\r\n"
				"and exit the command handler.\r\n"
		      "Usage: shutdown\r\n");
	} else if (match(args, "help")) {
		print("help - List the available commands, or explain one of them.\r\n"
		      "Usage: help [command]\r\n");
	} else if (*args != '\0') {
		print("No help available: that is not a known command.\r\n");
	} else {
		print("MPX commands. Type \"help <command>\" for details.\r\n"
		      "\r\n"
		      "  help [command]                List commands, or explain one\r\n"
		      "  version                       Show the version and build date\r\n"
			  "  alarm hh:mm:ss <message>       Create an independent alarm\r\n"
		      "  loadr3 [suspended]            Load proc1-proc5\r\n"
		      "  load <name>                   Load one test process\r\n"
		      "  delete <name>                 Delete a PCB\r\n"
		      "  block <name>                  Block a PCB\r\n"
		      "  unblock <name>                Unblock a PCB\r\n"
		      "  suspend <name>                Suspend a PCB\r\n"
		      "  resume <name>                 Resume a PCB\r\n"
		      "  resume all                    Resume all suspended PCBs\r\n"
		      "  set priority <name> <prio>    Change priority\r\n"
		      "  show pcb <name>               Show one PCB\r\n"
		      "  show ready                    Show ready PCBs\r\n"
		      "  show blocked                  Show blocked PCBs\r\n"
		      "  show all                      Show all PCBs\r\n"
		      "  show allocated memory         Show allocated heap blocks\r\n"
			  "  free memory <hex-address>     Free an allocated heap block\r\n"
		      "  show free memory              Show free heap blocks\r\n"
		      "  get time                      Show the current time\r\n"
		      "  set time hh:mm:ss             Set the current time\r\n"
		      "  get date                      Show the current date\r\n"
		      "  set date mm/dd/yy             Set the current date\r\n"
		      "  shutdown                      Halt MPX (asks for confirmation)\r\n"
			  "  allocate memory <size>		  Allocate heap memory\r\n	");
	}
}

static int clear_queue(struct pcb *(*get_head)(void))
{
	struct pcb *p;

	while ((p = get_head()) != NULL){
		if(pcb_remove(p) != 0){
			print("Error: could not remove a process during shutdown.\r\n");
			return -1;
		}

		pcb_free(p);
	}
	return 0;
}

/* Returns 1 if the user confirmed the shutdown, 0 if they backed out. */
static int cmd_shutdown(void)
{
	char answer[16];

	sys_req(IDLE);

	print("Shut down MPX? Type \"yes\" to confirm: ");
	if (sys_req(READ, COM1, answer, sizeof(answer)) < 0) {
		return 0;
	}
	if (strcmp(answer, "yes") !=0 &&
		strcmp(answer, "y") !=0){
			print("Shutdown cancelled.\r\n");
			return 0;
		}
	if (clear_queue(pcb_ready_head) != 0){
		return 0;
	}
	if (clear_queue(pcb_blocked_head) != 0){
		return 0;
	}
	if (clear_queue(pcb_suspended_ready_head) != 0){
		return 0;
	}
	if (clear_queue(pcb_suspended_blocked_head) != 0){
		return 0;
	}
	print("Exiting command handler...\r\n");

	return 1;

}


/*Command loop */
void command_handler(void)
{
	char line[LINE_MAX];

	print("\r\nWelcome to MPX " VERSION ". Type \"help\" for a list of commands.\r\n");

	for (;;) {
		const char *args;

		sys_req(IDLE);

		print("\r\nMPX> ");
		if (sys_req(READ, COM1, line, sizeof(line)) < 0) {
			continue;
		}

		if ((args = match(line, "help")) != 0) {
			cmd_help(args);
		} else if (match(line, "version") != 0) {
			cmd_version();
		} else if ((args = match(line, "alarm")) != 0) {
			alarm_create(args);
		} else if (match(line, "loadr3 suspended") != 0){
			cmd_loadr3(1);
		} else if (match(line, "loadr3") != 0){
			cmd_loadr3(0);
		} else if ((args = match(line, "load")) != 0){
			cmd_load(args);
		} else if ((args = match (line, "delete")) != 0){
			cmd_delete(args);
		} else if ((args = match(line, "block")) != 0){
			cmd_block(args);
		} else if ((args = match(line, "unblock")) != 0){
			cmd_unblock(args);
		} else if ((args = match(line, "suspend")) != 0){
			cmd_suspend(args);
		} else if (match(line, "resume all") != 0){
			cmd_resume_all();
		} else if ((args = match(line, "resume")) != 0){
			cmd_resume(args);
		} else if ((args = match(line, "set priority")) != 0){
			cmd_set_priority(args);
		} else if ((args = match(line, "show pcb")) != 0){
			cmd_show_pcb(args);
		} else if (match(line, "show ready") != 0){
			cmd_show_ready();
		} else if (match(line, "show blocked") != 0){
			cmd_show_blocked();
		} else if (match(line, "show all") != 0){
			cmd_show_all();
		} else if (match(line, "show allocated memory") != 0){
			cmd_show_allocated();
		} else if ((args = match(line, "free memory")) != 0){
			cmd_free_memory(args);
		} else if (match(line, "show free memory") != 0){
			cmd_show_free();
		} else if ((args = match(line, "allocate memory")) != 0){
			cmd_allocate_memory(args);
		} else if (match(line, "get time") != 0) {
			cmd_get_time();
		} else if ((args = match(line, "set time")) != 0) {
			cmd_set_time(args);
		} else if (match(line, "get date") != 0) {
			cmd_get_date();
		} else if ((args = match(line, "set date")) != 0) {
			cmd_set_date(args);
		} else if (match(line, "shutdown") != 0) {
			if (cmd_shutdown()) {
				sys_req(EXIT);

				for(;;){
					sys_req(EXIT);
				}
			}
		} else if (line[0] != '\0') {
			print("Unrecognized command. Type \"help\" for a list.\r\n");
		}
	}
}


