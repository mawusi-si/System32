#include <mpx/io.h>
#include <mpx/interrupts.h>
#include <mpx/rtc.h>

/*
 * Every register index we used below is s 0x80, so bit 7 of the value written
 * to 0x70 is always 0.
 */
#define RTC_INDEX	0x70
#define RTC_DATA	0x71

/* Register indices inside the RTC. */
#define RTC_SECONDS	0x00
#define RTC_MINUTES	0x02
#define RTC_HOURS	0x04
#define RTC_DAY		0x07
#define RTC_MONTH	0x08
#define RTC_YEAR	0x09
#define RTC_STATUS_A	0x0A
#define RTC_STATUS_B	0x0B

#define RTC_UIP		0x80	/* Status A bit 7: update in progress */
#define RTC_SET		0x80	/* Status B bit 7: halt updates while set */


#define RTC_UIP_POLL_LIMIT	1000000

static unsigned char rtc_read(unsigned char reg)
{
	outb(RTC_INDEX, reg);
	return inb(RTC_DATA);
}

static void rtc_write(unsigned char reg, unsigned char value)
{
	outb(RTC_INDEX, reg);
	outb(RTC_DATA, value);
}

/* The RTC stores each field as two BCD digits: 0x23 means twenty-three. */
static int bcd_to_decimal(unsigned char bcd)
{
	return ((bcd >> 4) * 10) + (bcd & 0x0f);
}

static unsigned char decimal_to_bcd(int value)
{
	return (unsigned char)(((value / 10) << 4) | (value % 10));
}

/* Spin until the RTC is not partway through its once-per-second update. */
static void rtc_wait_for_stable(void)
{
	int tries = RTC_UIP_POLL_LIMIT;

	while ((rtc_read(RTC_STATUS_A) & RTC_UIP) && tries > 0) {
		tries--;
	}
}

void rtc_get_time(int *hours, int *minutes, int *seconds)
{
	unsigned char h1, m1, s1;
	unsigned char h2, m2, s2;

	for (;;) {
		rtc_wait_for_stable();
		if (rtc_read(RTC_STATUS_A) & RTC_UIP) {
			continue;
		}

		h1 = rtc_read(RTC_HOURS);
		m1 = rtc_read(RTC_MINUTES);
		s1 = rtc_read(RTC_SECONDS);

		if (rtc_read(RTC_STATUS_A) & RTC_UIP) {
			continue;
		}

		h2 = rtc_read(RTC_HOURS);
		m2 = rtc_read(RTC_MINUTES);
		s2 = rtc_read(RTC_SECONDS);

		if(!(rtc_read(RTC_STATUS_A) & RTC_UIP) &&
		   h1 == h2 && m1 == m2 && s1 == s2) {
			break;
		}
	}

	*hours = bcd_to_decimal(h1);
	*minutes = bcd_to_decimal(m1);
	*seconds = bcd_to_decimal(s1);
}

void rtc_get_date(int *month, int *day, int *year)
{
	rtc_wait_for_stable();
	*month = bcd_to_decimal(rtc_read(RTC_MONTH));
	*day   = bcd_to_decimal(rtc_read(RTC_DAY));
	*year  = bcd_to_decimal(rtc_read(RTC_YEAR));
}

void rtc_set_time(int hours, int minutes, int seconds)
{
	cli();
	unsigned char status_b = rtc_read(RTC_STATUS_B);
	rtc_write(RTC_STATUS_B, status_b | RTC_SET);

	rtc_write(RTC_HOURS,   decimal_to_bcd(hours));
	rtc_write(RTC_MINUTES, decimal_to_bcd(minutes));
	rtc_write(RTC_SECONDS, decimal_to_bcd(seconds));

	rtc_write(RTC_STATUS_B, status_b & (unsigned char)~RTC_SET);
	sti();
}

void rtc_set_date(int month, int day, int year)
{
	cli();
	unsigned char status_b = rtc_read(RTC_STATUS_B);
	rtc_write(RTC_STATUS_B, status_b | RTC_SET);

	rtc_write(RTC_MONTH, decimal_to_bcd(month));
	rtc_write(RTC_DAY,   decimal_to_bcd(day));
	rtc_write(RTC_YEAR,  decimal_to_bcd(year));

	rtc_write(RTC_STATUS_B, status_b & (unsigned char)~RTC_SET);
	sti();
}
