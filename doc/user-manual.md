<<<<<<< HEAD
System 32 User Manual

1. Intro

    The MPX does not contain a keyboard or display. All interactions with the MPX happen over a serial connecting to COM1. Once it boots, it will display a welcome banner along with a command prompt. After typing in a command, press enter. MPX will read one line at a time. Once the command is executed it will return you to the prompt.
    
2. Editing a Command line
    Before pressing enter, you are able to edit the line you are on. I will list below the different keys that MPX will recognize
        -Printable characters: Inserted at the cursor position
        -Backspace/Delete: Removes character immediately to the left of the cursor
        -Forward Delete: Removes Character immediately to the right of the cursor
        -Left arrow: Moves cursor one character to the left
        -Right arrow: Moves cursor one character to the right
        -Up/Down Arrow: theres no effect right now
        -Enter/Return: Submits the line for processing
        -Tab and other control keys: ignored
3. Command Reference
     help [command]:
        Lists every available command with a one-line description
    version:
        will print the current MPX version string and the date/time the kernel was compiled
    get time:
        reads the on-board real-time clock and prints the current time in 24 hour format
    set time:
        writes a new time to the real-time clock. Hours, minutes, and seconds are seperated by colons, spaces, or slashes. Hours must be 0-23, minutes and seconds must be 0-59
    get date:
        Reads the real-time clock and prints the current date as mm/dd/yyyy
    set date mm/dd/yy:
        Writes a new date to the real-time-clock. The month must be 1-12, and the year is a two-digit value from 0-99. The day must be valid for the given month, including leap-year checks for February.
    shutdown:
        Asks for confirmation before halting MPX: "Type "yes" to confirm." Typing yes or y halts the system.
4. Errors
    If you type something that MPX does not recognize, it will print "unrecognized command. Type "help" for a list" and will return to the prompt. 

=======
# MPX R1 User Manual
The MPX R1 User Manual explains how to use the MPX operating system command
interface. It is intended for users who are unfamiliar with MPX and provides
the commands and information needed to interact with the system.

R1 provides a serial-based command interface that allows the user to view the
MPX version, read and change the system date and time, request command help,
and safely shut down the system.

## 1. Introduction

## 2. Starting MPX

## 3. MPX Command Prompt

## 4. Commands

### 4.1 help

### 4.2 version

### 4.3 get time

### 4.4 set time

### 4.5 get date

### 4.6 set date

### 4.7 shutdown

## 5. Keyboard Input

## 6. Error Messages

## 7. Example Session
>>>>>>> d867fa9fa20dd22e132d9687d4be16d1182f51b8
