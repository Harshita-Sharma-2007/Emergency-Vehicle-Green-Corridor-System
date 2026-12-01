CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -pedantic -O2
LDFLAGS = -lws2_32

TARGET = backend/green_corridor.exe
SRCS = backend/main.c backend/graph.c backend/minheap.c backend/dijkstra.c \
       backend/bfs.c backend/priority_queue.c backend/emergency.c \
       backend/traffic_signal.c backend/file_handler.c backend/server.c
HDRS = backend/graph.h backend/minheap.h backend/dijkstra.h \
       backend/bfs.h backend/priority_queue.h backend/emergency.h \
       backend/traffic_signal.h backend/file_handler.h

all: $(TARGET)

$(TARGET): $(SRCS) $(HDRS)
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET) $(LDFLAGS)

run: $(TARGET)
	./$(TARGET)

test: $(TARGET)
	./$(TARGET) --test

cli: $(TARGET)
	./$(TARGET) --cli

clean:
	del /Q backend\*.exe backend\*.o 2>nul || true

.PHONY: all run test cli clean
