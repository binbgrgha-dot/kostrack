#include "date_utils.h"

#include <assert.h>
#include <string.h>

int main(void)
{
    Date anchor, result;
    assert(date_parse("2027-01-31", &anchor));
    assert(date_add_months(&anchor, 1, &result));
    char text[11];
    date_format(&result, text, sizeof(text));
    assert(strcmp(text, "2027-02-28") == 0);

    assert(date_add_months(&anchor, 2, &result));
    date_format(&result, text, sizeof(text));
    assert(strcmp(text, "2027-03-31") == 0);

    assert(date_parse("2028-01-31", &anchor));
    assert(date_add_months(&anchor, 1, &result));
    date_format(&result, text, sizeof(text));
    assert(strcmp(text, "2028-02-29") == 0);

    assert(date_parse("2026-12-31", &anchor));
    assert(date_add_months(&anchor, 1, &result));
    date_format(&result, text, sizeof(text));
    assert(strcmp(text, "2027-01-31") == 0);

    assert(date_is_leap_year(2028));
    assert(!date_is_leap_year(2027));
    return 0;
}
