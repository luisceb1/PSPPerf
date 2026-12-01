# Independent static library, no PSP SDK or pthread dependency at source level.
BUILD_DIR ?= build-host
CFLAGS ?= -O2 -Wall -Wextra -Werror -std=c99
CPPFLAGS += -Iinclude
LIB = $(BUILD_DIR)/libpspperf_accel.a
OBJS = $(BUILD_DIR)/pixels.o $(BUILD_DIR)/ring.o

.PHONY: all
all: $(LIB)

$(BUILD_DIR):
	mkdir -p $@

$(BUILD_DIR)/pixels.o: src/pixels.c include/pspperf_accel.h include/pspperf_ring.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/ring.o: src/ring.c include/pspperf_accel.h include/pspperf_ring.h | $(BUILD_DIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(LIB): $(OBJS)
	$(AR) rcs $@ $^
