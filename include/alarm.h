#ifndef MPX_ALARM_H
#define MPX_ALARM_H

/*
 * make a independent alarm
 * args: hh:mm:ss followed by an nonempty, descriptive message
 * returns: 0 on success, -1 on failure or invalid input
 */

 int alarm_create(const char *args);

 #endif
