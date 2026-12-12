#ifndef KOSTRACK_DATABASE_H
#define KOSTRACK_DATABASE_H

#include <sqlite3.h>

sqlite3 *database_open(const char *path);
void database_close(void);
sqlite3 *database_get(void);
int database_init(const char *path);
int database_seed_if_empty(void);

#endif
