#ifndef MPX_COMMAND_HANDLER_H
#define MPX_COMMAND_HANDLER_H


/**
 Display a prompt, read a command from the user, and carry it out. Loops
 until the user confirms the shutdown command, then returns to kmain().
*/
void command_handler(void);

#endif
