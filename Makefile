CC = gcc
CFLAGS = -std=c99 -Wall -Wextra -g
TARGET = complaint_system
SRCS = complaint_system.c admin.c citizen.c officer.c
OBJS = $(SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

%.o: %.c header.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET) *.tmp

.PHONY: all clean
