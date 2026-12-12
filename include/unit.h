#ifndef KOSTRACK_UNIT_H
#define KOSTRACK_UNIT_H

typedef struct {
    int id;
    char name[128];
    long long monthly_price;
    char status[16];
    char description[256];
} Room;

int unit_create(const char *name, long long price, const char *description);
int unit_update(int id, const char *name, long long price, const char *description);
int unit_delete(int id);

#endif
