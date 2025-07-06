# Compiler
CC = gcc

# Compiler flags
CFLAGS = -std=c99 -Wall -Werror -pedantic -g

# Executable name
TARGET = mts

# Source and object files
SRCS = train_scheduler.c utils.c queue.c thread_routines.c
OBJS = $(SRCS:.c=.o)

# Default target
all: $(TARGET)

# Link
$(TARGET): $(OBJS)
	$(CC) $(OBJS) -o $(TARGET) -lpthread

# Compile rule
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Clean
clean:
	rm -f *.o $(TARGET)
