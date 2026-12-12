#include "database.h"
#include "server.h"

#include "civetweb.h"

#include <stdio.h>
#include <stdlib.h>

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

    printf("KOSTRACK running at http://127.0.0.1:8080\n");
    printf("Press Enter to stop.\n");
    getchar();

    mg_stop(ctx);
    database_close();
    return 0;
}
