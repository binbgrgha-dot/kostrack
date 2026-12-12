#include "database.h"
#include "server.h"

#include "civetweb.h"

#include <stdio.h>
#include <stdlib.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

int main(void)
{
    const char *database_path = getenv("KOSTRACK_DB_PATH");
    if (!database_path || !*database_path) {
        database_path = "database/kostrack.db";
    }

    if (!database_init(database_path)) {
        fprintf(stderr, "Database initialization failed\n");
        return 1;
    }
    if (!database_seed_if_empty()) {
        fprintf(stderr, "Initial room seed failed\n");
        database_close();
        return 1;
    }

    struct mg_context *ctx = server_start();
    if (!ctx) {
        fprintf(stderr, "HTTP server could not start on http://127.0.0.1:8080\n");
        database_close();
        return 1;
    }

    printf("KOSTRACK server started\n");
    fflush(stdout);

    for (;;) {
#ifdef _WIN32
        Sleep(1000);
#else
        sleep(1);
#endif
    }
}
