#include "search.h"

#include <string.h>
#include <ctype.h>

int linear_search_by_id(const SearchItem *items, size_t count, int id)
{
    if (!items) return -1;
    for (size_t i = 0; i < count; ++i) {
        if (items[i].id == id) return (int)i;
    }
    return -1;
}

static int contains_ignore_case(const char *text, const char *needle)
{
    size_t text_length = strlen(text);
    size_t needle_length = strlen(needle);
    if (needle_length == 0) return 1;
    if (needle_length > text_length) return 0;
    for (size_t i = 0; i + needle_length <= text_length; ++i) {
        size_t j = 0;
        for (; j < needle_length; ++j) {
            if (tolower((unsigned char)text[i + j]) !=
                tolower((unsigned char)needle[j])) break;
        }
        if (j == needle_length) return 1;
    }
    return 0;
}

int linear_search_by_name(const SearchItem *items, size_t count, const char *name)
{
    if (!items || !name) return -1;
    for (size_t i = 0; i < count; ++i) {
        if (contains_ignore_case(items[i].name, name)) return (int)i;
    }
    return -1;
}
