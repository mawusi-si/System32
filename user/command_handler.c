#include <mpx/device.h>
#include <mpx/rtc.h>
#include <mpx/pcb.h>
#include <string.h>
#include <sys_req.h>

#include "command_handler.h"

#define VERSION "R2 1.0"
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
		number = number * 10 + (*s - '0');
		s++;
		found = 1;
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

	print ("Suspended");

	if (p->suspended == SUSPENDED){
		print("Yes");
	}else{
		print("No");
	}
	print("\r\n");

	print ("priority: ");
	print_int(p->priority);
	print("\r\n\r\n");
}

static void cmd_create(const char *args)
{
	
}

static void cmd_help(const char *args)
{
	if (match(args, "version")) {
		print("version - Print the MPX version and the date it was built.\r\n"
		      "Usage: version\r\n");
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
		      "Usage: shutdown\r\n");
	} else if (match(args, "help")) {
		print("help - List the available commands, or explain one of them.\r\n"
		      "Usage: help [command]\r\n");
	} else if (*args != '\0') {
		print("No help available: that is not a known command.\r\n");
	} else {
		print("MPX commands. Type \"help <command>\" for details.\r\n"
		      "\r\n"
		      "  help [command]      List commands, or explain one\r\n"
		      "  version             Show the version and build date\r\n"
		      "  get time            Show the current time\r\n"
		      "  set time hh:mm:ss   Set the current time\r\n"
		      "  get date            Show the current date\r\n"
		      "  set date mm/dd/yy   Set the current date\r\n"
		      "  shutdown            Halt MPX (asks for confirmation)\r\n");
	}
}

/* Returns 1 if the user confirmed the shutdown, 0 if they backed out. */
static int cmd_shutdown(void)
{
	char answer[16];

	print("Shut down MPX? Type \"yes\" to confirm: ");
	if (sys_req(READ, COM1, answer, sizeof(answer)) < 0) {
		return 0;
	}
	if (strcmp(answer, "yes") == 0 || strcmp(answer, "y") == 0) {
		return 1;
	}
	print("Shutdown cancelled.\r\n");
	return 0;
}


/*Command loop */
void command_handler(void)
{
	char line[LINE_MAX];

	print("\r\nWelcome to MPX " VERSION ". Type \"help\" for a list of commands.\r\n");

	for (;;) {
		const char *args;

		print("\r\nMPX> ");
		if (sys_req(READ, COM1, line, sizeof(line)) < 0) {
			continue;
		}

		if ((args = match(line, "help")) != 0) {
			cmd_help(args);
		} else if (match(line, "version") != 0) {
			cmd_version();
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
				return;
			}
		} else if (line[0] != '\0') {
			print("Unrecognized command. Type \"help\" for a list.\r\n");
		}
	}
}


