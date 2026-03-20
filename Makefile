CC ?= cc
CFLAGS ?= -Wall -Wextra -pedantic -O2 -std=c11
LDFLAGS ?=

TARGET = monitor
SRCS = monitor.c process.c utils.c
OBJS = $(SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

%.o: %.c process.h utils.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
