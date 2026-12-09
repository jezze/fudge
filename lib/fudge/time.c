#include "cstring.h"
#include "time.h"

#define ZONES                           8
#define RULE_NONE                       0
#define RULE_EU                         1
#define RULE_US                         2

struct zone
{

    char *name;
    int offset;
    unsigned int rule;

};

static unsigned int dotm365[13] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334, 365};
static unsigned int dotm366[13] = {0, 31, 60, 91, 121, 152, 182, 213, 244, 274, 305, 335, 366};
static struct zone zones[ZONES] = {
    {"UTC", 0, RULE_NONE},
    {"WET", 0, RULE_EU},
    {"CET", 3600, RULE_EU},
    {"EET", 7200, RULE_EU},
    {"EST", -18000, RULE_US},
    {"CST", -21600, RULE_US},
    {"MST", -25200, RULE_US},
    {"PST", -28800, RULE_US}
};

static unsigned int isleapyear(unsigned int year)
{

    if ((year % 4) != 0)
        return 0;

    if ((year % 100) == 0)
        return ((year % 400) == 0);

    return 1;

}

unsigned int time_unixtime(unsigned int year, unsigned int month, unsigned int day, unsigned int hours, unsigned int minutes, unsigned int seconds)
{

    unsigned int pyear = year - 1;
    unsigned int dyear = 365 * (year - 1970) + (pyear / 4) - (pyear / 100) + (pyear / 400) - 477;
    unsigned int dmonth = isleapyear(year) ? dotm366[month - 1] : dotm365[month - 1];

    return ((dyear + dmonth + day - 1) * 86400) + ((hours * 3600) + (minutes * 60) + seconds);

}

static unsigned int getdotm(unsigned int year, unsigned int month)
{

    return isleapyear(year) ? dotm366[month] : dotm365[month];

}

static unsigned int getweekday(unsigned int unixtime)
{

    return (unixtime / 86400 + 4) % 7;

}

static unsigned int lastsunday(unsigned int year, unsigned int month)
{

    unsigned int last = getdotm(year, month) - getdotm(year, month - 1);

    return last - getweekday(time_unixtime(year, month, last, 0, 0, 0));

}

static unsigned int nthsunday(unsigned int year, unsigned int month, unsigned int n)
{

    return 1 + (7 - getweekday(time_unixtime(year, month, 1, 0, 0, 0))) % 7 + 7 * (n - 1);

}

static unsigned int isdaylight(struct zone *zone, unsigned int unixtime)
{

    struct time_date date = time_fromunix(unixtime);
    unsigned int start;
    unsigned int end;

    switch (zone->rule)
    {

    case RULE_EU:
        start = time_unixtime(date.year, 3, lastsunday(date.year, 3), 1, 0, 0);
        end = time_unixtime(date.year, 10, lastsunday(date.year, 10), 1, 0, 0);

        return unixtime >= start && unixtime < end;

    case RULE_US:
        start = time_unixtime(date.year, 3, nthsunday(date.year, 3, 2), 2, 0, 0) - zone->offset;
        end = time_unixtime(date.year, 11, nthsunday(date.year, 11, 1), 1, 0, 0) - zone->offset;

        return unixtime >= start && unixtime < end;

    }

    return 0;

}

struct time_date time_fromunix(unsigned int unixtime)
{

    struct time_date date;
    unsigned int days = unixtime / 86400;
    unsigned int rest = unixtime % 86400;

    date.hours = rest / 3600;
    date.minutes = rest % 3600 / 60;
    date.seconds = rest % 60;
    date.weekday = (days + 4) % 7;
    date.year = 1970;
    date.month = 1;

    while (days >= getdotm(date.year, 12))
    {

        days -= getdotm(date.year, 12);
        date.year++;

    }

    while (date.month < 12 && days >= getdotm(date.year, date.month))
        date.month++;

    date.day = days - getdotm(date.year, date.month - 1) + 1;

    return date;

}

int time_offset(char *zone, unsigned int unixtime)
{

    unsigned int i;

    for (i = 0; i < ZONES; i++)
    {

        if (cstring_match(zones[i].name, zone))
            return zones[i].offset + (isdaylight(&zones[i], unixtime) ? 3600 : 0);

    }

    return 0;

}

