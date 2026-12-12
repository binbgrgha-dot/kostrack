CC = C:/msys64/ucrt64/bin/gcc.exe
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -Iinclude -IC:/msys64/ucrt64/include
LIBS = -LC:/msys64/ucrt64/lib -lsqlite3 -lcivetweb -ljansson -lws2_32

SOURCES = backend/main.c backend/server.c backend/database.c backend/date_utils.c \
          backend/sorting.c backend/search.c backend/unit.c backend/tenant.c backend/payment.c
OBJECTS = $(SOURCES:.c=.o)

kostrack.exe: $(OBJECTS)
	$(CC) $(CFLAGS) -o $@ $(OBJECTS) $(LIBS)

backend/%.o: backend/%.c
	$(CC) $(CFLAGS) -c $< -o $@

test: kostrack.exe
	$(CC) $(CFLAGS) tests/test_date.c backend/date_utils.c -lsqlite3 -LC:/msys64/ucrt64/lib -o tests/test_date.exe
	tests/test_date.exe

clean:
	rm -f backend/*.o kostrack.exe tests/*.exe

.PHONY: test clean
