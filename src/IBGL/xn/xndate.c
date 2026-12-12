/* xndate.c -- NovaLogic's xn library: the date */
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "xn.h"

static char *s_szDays[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
static char *s_szMonths[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                              "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
static char s_szAmPm[] = "am";

/* 0x1000e240: the time now, as ctime gives it, without the end of line */
void xndate_Now(char *buf)
{
    time_t t;
    int n;
    char *p;

    if (buf == NULL)
        return;
    time(&t);
    strcpy(buf, ctime(&t));
    n = strlen(buf);
    if (n > 0) {
        p = buf + n - 1;
        do {
            if (isdigit(*p))
                break;
            *p = 0;
            n--;
            p--;
        } while (n > 0);
    }
}

/* 0x1000e2e0: "Mon Jan 01, 2004 01:02:03pm" (without the day name when
 * the day of the week is not known) */
void xndate_Format(char *buf, const XNDATE *d)
{
    int month, hour;

    if (buf == NULL || d == NULL)
        return;
    month = d->month - 1;
    if (month < 0)
        month = 0;
    else if (month > 11)
        month = 11;
    hour = d->hour;
    if (hour > 11) {
        s_szAmPm[0] = 'p';
        if (hour > 12)
            hour -= 12;
    } else {
        s_szAmPm[0] = 'a';
        if (hour == 0)
            hour = 12;
    }
    if (d->wday >= 0 && d->wday <= 6)
        sprintf(buf, "%s %s %2.2ld, %4.4ld %2.2ld:%2.2ld:%2.2ld%s", s_szDays[d->wday],
                s_szMonths[month], d->day, d->year, hour, d->minute, d->second, s_szAmPm);
    else
        sprintf(buf, "%s %2.2ld, %4.4ld %2.2ld:%2.2ld:%2.2ld%s",
                s_szMonths[month], d->day, d->year, hour, d->minute, d->second, s_szAmPm);
}
