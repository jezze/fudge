struct time_date
{

    unsigned int year;
    unsigned int month;
    unsigned int day;
    unsigned int hours;
    unsigned int minutes;
    unsigned int seconds;
    unsigned int weekday;

};

unsigned int time_unixtime(unsigned int year, unsigned int month, unsigned int day, unsigned int hours, unsigned int minutes, unsigned int seconds);
struct time_date time_fromunix(unsigned int unixtime);
int time_offset(char *zone, unsigned int unixtime);
