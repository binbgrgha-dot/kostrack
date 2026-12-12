#ifndef KOSTRACK_SEARCH_H
#define KOSTRACK_SEARCH_H

#include <stddef.h>

typedef struct {
    int id;
    char name[128];
} SearchItem;

int linear_search_by_id(const SearchItem *items, size_t count, int id);
int linear_search_by_name(const SearchItem *items, size_t count, const char *name);

#endif
