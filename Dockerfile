FROM ubuntu:24.04 AS build

RUN apt-get update && apt-get install -y gcc make pkg-config libsqlite3-dev libjansson-dev libcivetweb-dev && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY . .

RUN gcc -std=c11 -Wall -Wextra -Wpedantic \
    -Iinclude -I/usr/include \
    backend/main.c backend/server.c backend/database.c backend/date_utils.c \
    backend/sorting.c backend/search.c backend/unit.c backend/tenant.c backend/payment.c \
    -lsqlite3 -lcivetweb -ljansson -lpthread -ldl -o kostrack

FROM ubuntu:24.04
RUN apt-get update && apt-get install -y libsqlite3-0 libjansson4 libcivetweb1 ca-certificates && rm -rf /var/lib/apt/lists/*

WORKDIR /app
COPY --from=build /app/kostrack /app/kostrack
COPY --from=build /app/database /app/database
COPY --from=build /app/frontend /app/frontend

ENV PORT=8080
EXPOSE 8080
CMD ["/app/kostrack"]
