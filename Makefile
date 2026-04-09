CC     = gcc
CFLAGS = -Wall -Wextra -g -O2 -Isrc -MMD -MP
LDFLAGS = -lm -pthread

SRCS = src/sensors/sensors.c \
       src/filter/filter.c \
       src/buffer/buffer.c \
       src/stats/stats.c \
       src/ble/ble.c \
       src/rtos/rtos.c \
       src/main.c

OBJS   = $(SRCS:.c=.o)
DEPS   = $(OBJS:.o=.d)
TARGET = borda_env

# Build the executable (default target).
all: $(TARGET)

# Link all object files into the final binary.
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# Compile each source file into an object file.
# -MMD -MP generates a .d dependency file alongside each .o so that Make
# automatically rebuilds a translation unit when any of its headers change.
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Remove all build artefacts.
clean:
	rm -f $(OBJS) $(DEPS) $(TARGET)

# Full rebuild from scratch.
re: clean all

# Pull in the auto-generated header dependency files.
# The leading dash suppresses errors on the first build when no .d files exist yet.
-include $(DEPS)