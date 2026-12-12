#include "sorting.h"

#include <string.h>

void bubble_sort_invoices(InvoiceSortItem *items, size_t count)
{
    if (!items || count < 2) return;
    for (size_t end = count; end > 1; --end) {
        for (size_t i = 1; i < end; ++i) {
            if (strcmp(items[i - 1].due_date, items[i].due_date) > 0) {
                InvoiceSortItem temporary = items[i - 1];
                items[i - 1] = items[i];
                items[i] = temporary;
            }
        }
    }
}
