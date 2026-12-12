#include "date_utils.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

static int s_floor_div(int a, int b)
{
    int result = a / b;
    if (a % b != 0 && ((a < 0) != (b < 0))) {
        result--;
    }
    return result;
}

bool date_is_leap_year(int year)
{
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int date_days_in_month(int year, int month)
{
    static const int days[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
    if (month < 1 || month > 12) return 0;
    if (month == 2 && date_is_leap_year(year)) return 29;
    return days[month - 1];
}

bool date_is_valid(int year, int month, int day)
{
    return year >= 1970 && month >= 1 && month <= 12 &&
           day >= 1 && day <= date_days_in_month(year, month);
}

bool date_parse(const char *text, Date *date)
{
    if (!text || !date || strlen(text) != 10 ||
        text[4] != '-' || text[7] != '-') {
        return false;
    }
    if (sscanf(text, "%d-%d-%d", &date->year, &date->month, &date->day) != 3) {
        return false;
    }
    return date_is_valid(date->year, date->month, date->day);
}

void date_format(const Date *date, char *text, size_t capacity)
{
    if (text && capacity >= 11) {
        snprintf(text, capacity, "%04d-%02d-%02d",
                 date->year, date->month, date->day);
    }
}

bool date_add_months(const Date *anchor, int months, Date *result)
{
    if (!anchor || !result || months < 0) return false;

    long total = (long)anchor->year * 12 + (anchor->month - 1) + months;
    result->year = (int)s_floor_div((int)total, 12);
    result->month = (int)(total - (long)result->year * 12) + 1;
    int max_day = date_days_in_month(result->year, result->month);
    result->day = anchor->day < max_day ? anchor->day : max_day;
    return true;
}

static long date_to_days(const Date *date)
{
    long y = date->year - (date->month <= 2 ? 1 : 0);
    long era = s_floor_div((int)y, 400);
    long year_of_era = y - era * 400;
    long month = date->month + (date->month > 2 ? -3 : 9);
    long day_of_year = (153 * month + 2) / 5 + date->day - 1;
    long day_of_era = year_of_era * 365 + year_of_era / 4 -
                      year_of_era / 100 + day_of_year;
    return era * 146097 + day_of_era;
}

int date_diff_days(const Date *a, const Date *b)
{
    if (!a || !b) return 0;
    return (int)(date_to_days(a) - date_to_days(b));
}

void date_today(char *text, size_t capacity)
{
    time_t now = time(NULL);
    struct tm *local = localtime(&now);
    if (local && text && capacity >= 11) {
        snprintf(text, capacity, "%04d-%02d-%02d",
                 local->tm_year + 1900, local->tm_mon + 1, local->tm_mday);
    }
}

const char *invoice_status_for_date(const char *due_date)
{
    Date today, due;
    char today_text[11];
    date_today(today_text, sizeof(today_text));
    if (!date_parse(today_text, &today) || !date_parse(due_date, &due)) {
        return "UPCOMING";
    }
    int diff = date_diff_days(&due, &today);
    if (diff < 0) return "OVERDUE";
    if (diff == 0) return "DUE_TODAY";
    if (diff <= 7) return "DUE_SOON";
    return "UPCOMING";
}
