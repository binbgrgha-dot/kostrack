#ifndef KOSTRACK_TENANT_H
#define KOSTRACK_TENANT_H

typedef struct {
    int id;
    char full_name[128];
    char phone[32];
    int room_id;
    char room_name[128];
    char start_date[11];
    int duration_months;
    long long rent_price;
    char status[16];
} Tenant;

int tenant_create(const char *name, const char *phone, int room_id,
                  const char *start_date, int duration_months, long long rent_price);
int tenant_finish(int id);

#endif
