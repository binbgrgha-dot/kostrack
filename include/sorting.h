#ifndef KOSTRACK_SORTING_H
#define KOSTRACK_SORTING_H

#include <stddef.h>

typedef struct {
    int id;
    char due_date[11];
} InvoiceSortItem;

void bubble_sort_invoices(InvoiceSortItem *items, size_t count);

#endif
