#ifndef MPX_RTC_H
#define MPX_RTC_H

/*
 All values are passed and returned as decimals; The BCD encoding used by the RTC hardware is handled inside rtc.c.
*/

/** Read the current time from the RTC. Hours are 0-23. */
void rtc_get_time(int *hours, int *minutes, int *seconds);

/** Read the current date from the RTC. Year is the two digit year, 0-99. */
void rtc_get_date(int *month, int *day, int *year);

/** Write a new time to the RTC. */
void rtc_set_time(int hours, int minutes, int seconds);

/** Write a new date to the RTC. */
void rtc_set_date(int month, int day, int year);

#endif
