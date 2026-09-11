# MPX R1 User Manual

## 1. Introduction

The MPX R1 User Manual explains how to use the MPX operating system command interface. It is intended for users who are unfamiliar with MPX and provides the commands and information needed to interact with the system.

R1 provides a serial-based command interface that allows the user to view the MPX version, read and change the system date and time, request command help, and safely shut down the system.

## 2. Starting MPX

To start MPX, open a terminal in the MPX project directory and build the system:

```
make
```

After the build completes, start MPX with:

```
./mpx.sh
```

MPX will initialize the system and display the command interface. When MPX is ready, the user will see a welcome message followed by the `MPX>` prompt.

Example:

```
Welcome to MPX R1 1.0. Type "help" for a list of commands.

MPX>
```

The `MPX>` prompt means that MPX is ready to receive a command.

## 3. MPX Command Prompt

MPX uses a text-based command interface through the serial port. Commands are entered at the `MPX>` prompt.

After entering a command, press **Enter** to execute it. MPX will display the result and then provide another `MPX>` prompt.

For example:

```
MPX> version
MPX version R1 1.0
Compiled Sep 10 2026 at 14:32:24

MPX>
```

Commands must be entered using the command names and formats described in this manual.

## 4. Commands

### 4.1 help

The `help` command displays information about the available MPX commands.

Usage:

```
help
```

Example:

```
MPX> help
```

The command can also be used with a specific command to display additional information.

Usage:

```
help <command>
```

Example:

```
MPX> help set time
```

This displays the purpose, usage, and an example for the `set time` command.

The available commands are:

```
help [command]
version
get time
set time hh:mm:ss
get date
set date mm/dd/yy
shutdown
```

### 4.2 version

The `version` command displays the current MPX version and the date and time when the system was compiled.

Usage:

```
version
```

Example:

```
MPX> version
MPX version R1 1.0
Compiled Sep 10 2026 at 14:32:24
```

The version information is updated for each module.

### 4.3 get time

The `get time` command displays the current system time stored in the real-time clock.

Usage:

```
get time
```

Example:

```
MPX> get time
The current time is 18:38:38
```

The time is displayed using a 24-hour clock in the format:

```
hh:mm:ss
```

### 4.4 set time

The `set time` command changes the current system time.

Usage:

```
set time hh:mm:ss
```

The system uses a 24-hour clock. Hours must be between 0 and 23. Minutes and seconds must be between 0 and 59.

Example:

```
MPX> set time 18:35:00
The current time is 18:35:00
```

If an invalid time is entered, MPX displays an error message instead of changing the time.

### 4.5 get date

The `get date` command displays the current system date stored in the real-time clock.

Usage:

```
get date
```

Example:

```
MPX> get date
The current date is 09/10/2026
```

The date is displayed in the format:

```
mm/dd/yyyy
```

### 4.6 set date

The `set date` command changes the current system date.

Usage:

```
set date mm/dd/yy
```

The month must be between 1 and 12. The day must be valid for the specified month. The year is entered as a two-digit value between 00 and 99.

Example:

```
MPX> set date 09/10/26
The current date is 09/10/2026
```

MPX checks that the selected day exists in the specified month. Leap years are also taken into account when setting February dates.

### 4.7 shutdown

The `shutdown` command exits the MPX command handler and allows the system to halt.

Usage:

```
shutdown
```

MPX asks the user for confirmation before shutting down.

Example:

```
MPX> shutdown
Shut down MPX? Type "yes" to confirm: yes
klogv: Starting system shutdown procedure...
klogv: Halting CPU...
```

To cancel the shutdown, enter anything other than `yes` or `y`.

Example:

```
MPX> shutdown
Shut down MPX? Type "yes" to confirm: no
Shutdown cancelled.
```

## 5. Keyboard Input

MPX receives user input through the serial port rather than a standard keyboard device.

The command interface supports normal alphanumeric characters, spaces, and special keyboard keys.

Supported input includes:

* Letters `A-Z` and `a-z`
* Numbers `0-9`
* Space
* Backspace
* Delete
* Left arrow
* Right arrow
* Up arrow
* Down arrow
* Carriage return
* Newline

Backspace and Delete can be used to remove characters while entering a command. The left and right arrow keys can be used to move the cursor within the current input.

The up and down arrow keys are recognized but do not provide command history.

Because serial input does not automatically echo characters, MPX provides user feedback while characters are entered.

## 6. Error Messages

MPX provides messages when a command is not recognized or when invalid information is entered.

### Unknown command

If an unknown command is entered, MPX displays:

```
Unrecognized command. Type "help" for a list.
```

The user can then enter `help` to see the available commands.

### Invalid time

If an invalid time is entered, MPX displays an error describing the valid range.

For example:

```
Error: hours must be between 0 and 23.
```

### Invalid date

If an invalid date is entered, MPX displays an error.

For example:

```
Error: that day does not exist in the month given.
```

### Incorrect command format

If a command does not contain the required information, MPX displays the correct usage.

For example:

```
Usage: set time hh:mm:ss   (24 hour clock)
```

The user can also use the `help` command to see the correct format for a command.

## 7. Example Session

The following is an example of a typical MPX R1 session:

```
Welcome to MPX R1 1.0. Type "help" for a list of commands.

MPX> help
MPX commands. Type "help <command>" for details.

  help [command]      List commands, or explain one
  version             Show the version and build date
  get time            Show the current time
  set time hh:mm:ss   Set the current time
  get date            Show the current date
  set date mm/dd/yy   Set the current date
  shutdown            Halt MPX (asks for confirmation)

MPX> version
MPX version R1 1.0
Compiled Sep 10 2026 at 14:32:24

MPX> get time
The current time is 18:38:38

MPX> set time 18:35:00
The current time is 18:35:00

MPX> get date
The current date is 09/10/2026

MPX> set date 09/10/26
The current date is 09/10/2026

MPX> shutdown
Shut down MPX? Type "yes" to confirm: yes
klogv: Starting system shutdown procedure...
klogv: Halting CPU...
```

The session ends after the shutdown command is confirmed.
