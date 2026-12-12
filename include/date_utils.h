#ifndef KOSTRACK_DATE_UTILS_H
#define KOSTRACK_DATE_UTILS_H

#include <stdbool.h>
#include <stddef.h>

typedef struct {
    int year;
    int month;
    int day;
} Date;

bool date_parse(const char *text, Date *date);
void date_format(const Date *date, char *text, size_t capacity);
bool date_is_valid(int year, int month, int day);
bool date_is_leap_year(int year);
int date_days_in_month(int year, int month);
bool date_add_months(const Date *anchor, int months, Date *result);
int date_diff_days(const Date *a, const Date *b);
void date_today(char *text, size_t capacity);
const char *invoice_status_for_date(const char *due_date);

#endif
